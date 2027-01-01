// SPDX-License-Identifier: Apache-2.0
#include "schoolprofile.h"
#include <QtWidgets>
#include "qlcfixturedefcache.h"
#include "qlcfixturemode.h"
#include "qlccapability.h"
#include "../fixtureeditor/fixtureeditor.h"

namespace SchoolProfile {
static QString validate(QLCFixtureDef *def)
{
    if (def->manufacturer().trimmed().isEmpty() || def->model().trimmed().isEmpty())
        return "Hersteller und Modell fehlen oder sind unvollständig.";
    for (auto channel : def->channels())
    {
        if (channel->name().trimmed().isEmpty() || def->channel(channel->name()) != channel)
            return "Jeder Kanal braucht einen eindeutigen Namen.";
        QBitArray used(256);
        for (auto cap : channel->capabilities())
        {
            if (cap->min() > cap->max())
                return QString("Ungültiger Bereich in „%1“.").arg(channel->name());
            for (int i = cap->min(); i <= cap->max(); ++i)
            {
                if (used.testBit(i))
                    return QString("„%1“ hat überlappende Bereiche bei %2.").arg(channel->name()).arg(i);
                used.setBit(i);
            }
        }
    }
    if (def->modes().isEmpty())
        return "Unter „Modi“ einen Modus mit den gewünschten Kanälen anlegen.";
    for (auto mode : def->modes())
    {
        if (mode->name().trimmed().isEmpty() || def->mode(mode->name()) != mode)
            return "Jeder Modus braucht einen eindeutigen Namen.";
        const uint size = mode->channels().size();
        if (!size)
            return QString("Dem Modus „%1“ sind keine Kanäle zugeordnet.").arg(mode->name());
        for (uint i = 0; i < size; ++i)
        {
            const uint target = mode->channelActsOn(i);
            if (target != QLCChannel::invalid() && target >= size)
                return QString("Ungültiger Zielkanal im Modus „%1“.").arg(mode->name());
        }
        for (const auto &head : mode->heads())
            for (uint index : head.channels())
                if (index >= size)
                    return QString("Ungültige Kanalzuordnung im Kopf von „%1“.").arg(mode->name());
    }
    return {};
}

// The library loader tolerates broken references and silently drops overlapping
// capabilities. Check the original numbers before accepting a patch.
QString load(const QString &path, Draft &result)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        return file.errorString();
    const auto data = file.readAll();
    QXmlStreamReader xml(data);
    QMap<QString, QStringList> modes;
    QMap<QString, int> counts;
    if (!xml.readNextStartElement() || xml.name() != QStringLiteral("FixtureDefinition"))
        return "Keine QXF-Fixturedefinition.";
    while (xml.readNextStartElement())
    {
        const auto name = xml.attributes().value("Name").toString();
        if (xml.name() == QStringLiteral("Channel"))
        {
            if (name.trimmed().isEmpty() || counts.contains(name))
                return "Fehlender oder doppelter Kanalname.";
            counts[name] = 0;
            while (xml.readNextStartElement())
            {
                if (xml.name() == QStringLiteral("Capability"))
                {
                    bool okMin, okMax;
                    int lo = xml.attributes().value("Min").toInt(&okMin);
                    int hi = xml.attributes().value("Max").toInt(&okMax);
                    if (!okMin || !okMax || lo < 0 || hi > 255 || lo > hi)
                        return QString("Ungültiger DMX-Bereich in „%1“.").arg(name);
                    ++counts[name];
                }
                xml.skipCurrentElement();
            }
        }
        else if (xml.name() == QStringLiteral("Mode"))
        {
            if (modes.contains(name))
                return "Doppelter Modusname.";
            auto &channels = modes[name];
            while (xml.readNextStartElement())
            {
                if (xml.name() != QStringLiteral("Channel"))
                {
                    xml.skipCurrentElement();
                    continue;
                }
                bool ok;
                int index = xml.attributes().value("Number").toInt(&ok);
                if (!ok || index != channels.size())
                    return QString("Kanalnummern in „%1“ müssen fortlaufend bei 0 beginnen.").arg(name);
                channels << xml.readElementText();
            }
        }
        else
            xml.skipCurrentElement();
    }
    while (!xml.atEnd())
        xml.readNext();
    if (xml.hasError())
        return QString("QXF-Fehler in Zeile %1 · %2").arg(xml.lineNumber()).arg(xml.errorString());

    Draft def(new QLCFixtureDef);
    if (def->loadXML(path) != QFile::NoError || def->channels().size() != counts.size()
        || def->modes().size() != modes.size())
        return "Die QXF-Datei konnte nicht vollständig gelesen werden.";
    for (auto ch : def->channels())
        if (counts.value(ch->name()) && counts.value(ch->name()) != ch->capabilities().size())
            return QString("Fehlerhafte oder überlappende Wertebereiche in „%1“.").arg(ch->name());
    for (auto mode : def->modes())
    {
        QStringList actual;
        for (auto ch : mode->channels())
            actual << ch->name();
        if (actual != modes.value(mode->name()))
            return QString("Ungültige Kanalzuordnung in „%1“.").arg(mode->name());
    }
    const auto error = validate(def.get());
    if (error.isEmpty())
        result = std::move(def);
    return error;
}

Draft edit(QWidget *parent, Draft draft)
{
    QDialog dialog(parent);
    auto layout = new QVBoxLayout(&dialog);
    auto def = draft.release(); // QLCFixtureEditor owns its working copy
    auto editor = new QLCFixtureEditor(&dialog, def, "Fixture-Profil");
    layout->addWidget(editor);
    dialog.resize(870, 630);
    dialog.setStyleSheet("QTabBar::tab {min-width:65px;} QTreeWidget::item {padding:4px;}"
                         "QToolButton {background:#35404e; border-radius:4px; padding:3px;}"
                         "QToolButton:hover {background:#24514e;} QHeaderView::section {padding:5px;}"
                         "QComboBox, QSpinBox, QLineEdit {padding:4px 8px;}");
    if (!def->channels().isEmpty())
    {
        editor->m_tab->setCurrentIndex(2);
        editor->m_channelList->expandAll();
    }
    auto hint = new QLabel("Kanäle per Doppelklick bearbeiten. Unter „Modi“ die DMX-Reihenfolge festlegen.");
    hint->setWordWrap(true);
    hint->setTextFormat(Qt::PlainText);
    layout->addWidget(hint);
    auto buttons = new QDialogButtonBox;
    buttons->addButton("Abbrechen", QDialogButtonBox::RejectRole);
    buttons->addButton("Profil übernehmen", QDialogButtonBox::AcceptRole)->setObjectName("primary");
    layout->addWidget(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        editor->applyPhysical();
        auto error = validate(def);
        if (!error.isEmpty())
        {
            hint->setStyleSheet("color:#ff997e");
            hint->setText(error);
            return;
        }
        dialog.accept();
    });
    if (dialog.exec() != QDialog::Accepted)
        return {};
    return Draft(new QLCFixtureDef(def));
}

QLCFixtureDef *store(QLCFixtureDefCache *cache, Draft &draft)
{
    const auto dir = QLCFixtureDefCache::userDefinitionDirectory();
    const QString path = dir.filePath(QUuid::createUuid().toString(QUuid::WithoutBraces) + ".qxf");
    const auto base = draft->model();
    const auto models = cache->models(draft->manufacturer());
    for (int i = 2; models.contains(draft->model()); ++i)
        draft->setModel(base + QString(" (%1)").arg(i));
    if (!dir.mkpath(".") || draft->saveXML(path) != QFile::NoError)
        return nullptr;
    // Reload to rebuild the head caches after channel/group edits.
    Draft saved;
    if (!load(path, saved).isEmpty())
    {
        QFile::remove(path);
        return nullptr;
    }
    saved->setDefinitionSourceFile(path);
    saved->setLoaded(true);
    saved->setIsUser(true);
    if (!cache->addFixtureDef(saved.get()))
    {
        QFile::remove(path);
        return nullptr;
    }
    return saved.release();
}
}

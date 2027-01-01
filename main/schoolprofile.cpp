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

Draft edit(QWidget *parent, Draft draft, QString &mode, const QString &channel, int address)
{
    QDialog dialog(parent);
    auto layout = new QVBoxLayout(&dialog);
    auto def = draft.release(); // QLCFixtureEditor owns its working copy
    auto editor = new QLCFixtureEditor(&dialog, def, "Fixture-Profil");
    dialog.setObjectName("profileEditor");
    dialog.setStyleSheet(R"(
        QDialog#profileEditor {background:#141a1f;}
        QDialog#profileEditor QLabel {background:transparent;}
        QDialog#profileEditor QTreeWidget {background:#192128;}
        QTabBar::tab {min-width:72px; padding:9px 16px; border:none; background:#1b2228;}
        QTabBar::tab:selected {border-bottom:2px solid #61e0bf; color:#61e0bf;}
        QTreeWidget::item {padding:7px 4px; border:0;}
        QTreeWidget::item:selected {background:#19423b;}
        QTableWidget {gridline-color:#303c47; background:#192128; border:1px solid #33414d;}
        QTableWidget::item {padding:3px;}
        QTableWidget::item:selected {background:#204840; color:white;}
        QTableWidget QLineEdit {padding:0 3px;}
        QToolButton {background:#2c3742; border-radius:5px; padding:5px;}
        QToolButton:hover {background:#24514e;}
        QHeaderView::section {padding:6px; background:#232d36;}
        QComboBox, QSpinBox, QLineEdit {padding:5px 9px;}
        QGroupBox {border:1px solid #32414b; margin-top:12px; padding-top:9px; border-radius:7px;}
        QGroupBox::title {subcontrol-origin:margin; left:12px; color:#c8d6dd;}
        #rangeHelp {color:#b4c6ce; font-size:12px;}
        #channelTitle {color:#65dfbf; font-weight:bold; padding-top:6px;}
        #profileTitle {font-size:21px; font-weight:bold;}
    )");
    auto heading = new QLabel(def->model().isEmpty() ? "Neues Profil" : def->name());
    heading->setObjectName("profileTitle");
    heading->setTextFormat(Qt::PlainText);
    layout->addWidget(heading);
    auto scroll = new QScrollArea;
    scroll->setWidgetResizable(true);
    scroll->setFrameShape(QFrame::NoFrame);
    auto content = new QWidget;
    auto inner = new QVBoxLayout(content);
    inner->setContentsMargins(0,0,0,0);
    inner->addWidget(editor);
    scroll->setWidget(content);
    layout->addWidget(scroll, 1);
    editor->enableInspector(mode, channel, address);
    dialog.resize(1160, 800);
    if (auto screen = parent->window()->windowHandle() ? parent->window()->windowHandle()->screen() : QGuiApplication::primaryScreen())
        dialog.resize(dialog.size().boundedTo(screen->availableGeometry().size() - QSize(36,68)));
    auto hint = new QLabel("Neue Kanäle unter „Modi“ zuordnen. Die Originaldatei bleibt unverändert.");
    hint->setWordWrap(true);
    hint->setTextFormat(Qt::PlainText);
    auto actions = new QHBoxLayout;
    actions->addWidget(hint,1);
    auto buttons = new QDialogButtonBox;
    buttons->addButton("Abbrechen", QDialogButtonBox::RejectRole);
    buttons->addButton("Profil übernehmen", QDialogButtonBox::AcceptRole)->setObjectName("primary");
    actions->addWidget(buttons);
    layout->addLayout(actions);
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
    mode = editor->selectedMode();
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

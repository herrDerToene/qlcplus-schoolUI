// SPDX-License-Identifier: Apache-2.0
#include "schooldesk.h"
#include "schoolprofile.h"

#include <QtWidgets>
#include "app.h"
#include "doc.h"
#include "inputoutputmap.h"
#include "inputoutputmanager.h"
#include "qlccapability.h"
#include "qlcfixturedef.h"
#include "qlcfixturemode.h"
#include "simpledesk.h"

namespace {
const QString manualMaker = "School Desk";
const int bankSize = 12;

QIcon deskIcon(const QString &name)
{
    return QIcon(":/school/icons/" + name + ".svg");
}

QString number(int n)
{
    return QString("%1").arg(n, 3, 10, QChar('0'));
}

SchoolProfile::Draft manualProfile(QString model, const QStringList &labels)
{
    SchoolProfile::Draft def(new QLCFixtureDef);
    def->setManufacturer(manualMaker);
    def->setModel(model);
    def->setAuthor(manualMaker);
    def->setType(QLCFixtureDef::Dimmer);
    auto mode = new QLCFixtureMode(def.get());
    mode->setName("Standard");
    def->addMode(mode);
    for (const QString &label : labels)
    {
        auto channel = new QLCChannel;
        channel->setName(label);
        channel->setGroup(QLCChannel::Intensity);
        channel->addCapability(new QLCCapability(0, 255, label));
        def->addChannel(channel);
        mode->insertChannel(channel, mode->channels().size());
    }
    return def;
}

void releaseChannel(uint address)
{
    auto desk = SimpleDesk::instance();
    if (desk->isChannelOverridden(address))
        desk->resetChannel(address);
}

void releaseChannels(Fixture *fx)
{
    for (uint i = 0; i < fx->channels(); ++i)
        releaseChannel(fx->channelAddress(i));
}

void editFixture(QWidget *parent, Doc *doc, Fixture *fx)
{
    if (!doc->inputOutputMap()->universesCount())
    {
        QMessageBox::information(parent, "Kein Universum",
            "Bitte unter Einstellungen → Ein- und Ausgänge ein Universum hinzufügen.");
        return;
    }
    if (fx && fx->lastUniverse() != fx->universe())
    {
        QMessageBox::information(parent, "Mehrere Universen",
            "Universumsübergreifende Fixtures bitte in der vollständigen QLC+-Ansicht bearbeiten.");
        return;
    }
    QDialog dialog(parent);
    dialog.setWindowTitle(fx ? "Fixture bearbeiten" : "Fixture hinzufügen");
    dialog.setMinimumWidth(570);
    auto form = new QFormLayout(&dialog);
    form->setSpacing(12);
    auto name = new QLineEdit(fx ? fx->name() : QString());
    name->setPlaceholderText("z. B. Front links");
    form->addRow("Name", name);
    auto source = new QComboBox;
    source->addItems({"Manuell", "Bibliothek"});
    auto tools = new QHBoxLayout;
    tools->addWidget(source, 1);
    auto importButton = new QPushButton(deskIcon("open"), "QXF importieren …");
    tools->addWidget(importButton);
    form->addRow("Profil", tools);
    auto pages = new QStackedWidget;
    form->addRow(pages);
    auto manual = new QWidget;
    auto layout = new QFormLayout(manual);
    auto count = new QSpinBox;
    count->setRange(1, 512);
    layout->addRow("Kanalanzahl", count);
    auto names = new QPlainTextEdit;
    names->setPlaceholderText("Optional ein Name pro Zeile");
    names->setMaximumHeight(110);
    layout->addRow("Kanalnamen", names);
    pages->addWidget(manual);

    auto library = new QWidget;
    auto fields = new QFormLayout(library);
    auto maker = new QComboBox;
    auto model = new QComboBox;
    auto mode = new QComboBox;
    fields->addRow("Hersteller", maker);
    fields->addRow("Modell", model);

    pages->addWidget(library);
    auto summary = new QLabel;
    summary->setTextFormat(Qt::PlainText);
    summary->setWordWrap(true);
    pages->addWidget(summary);
    SchoolProfile::Draft draft;
    auto cache = doc->fixtureDefCache();
    auto definition = [&]() -> QLCFixtureDef * {
        if (source->currentIndex() == 2)
            return draft.get();
        if (source->currentIndex() == 1 && model->currentIndex() >= 0)
            return cache->fixtureDef(maker->currentText(), model->currentText());
        return nullptr;
    };
    auto details = new QHBoxLayout;
    auto edit = new QPushButton(deskIcon("edit"), "Profil bearbeiten …");
    auto save = new QPushButton(deskIcon("save-as"), "QXF exportieren …");
    details->addWidget(edit);
    details->addWidget(save);
    form->addRow(details);
    form->addRow("Modus", mode);
    auto preview = new QTreeWidget;
    preview->setHeaderLabels({"Kanal", "Gruppe", "Wertebereiche"});
    preview->setMinimumHeight(147);
    preview->setMaximumHeight(240);
    preview->setAlternatingRowColors(true);
    preview->setStyleSheet("QTreeWidget::item {padding:3px;} QHeaderView::section {padding:4px;}");
    preview->header()->setSectionResizeMode(0, QHeaderView::Stretch);
    preview->header()->setSectionResizeMode(1, QHeaderView::ResizeToContents);
    preview->header()->setStretchLastSection(false);
    form->addRow(preview);
    QObject::connect(mode, QOverload<int>::of(&QComboBox::currentIndexChanged), &dialog, [&] {
        preview->clear();
        auto def = definition();
        auto selected = def ? def->mode(mode->currentData().toString()) : nullptr;
        if (!selected)
            return;
        int n = 0;
        for (auto ch : selected->channels())
        {
            QString group = QLCChannel::groupToString(ch->group());
            if (ch->colour() != QLCChannel::NoColour)
                group += " · " + QLCChannel::colourToString(ch->colour());
            if (ch->controlByte() == QLCChannel::LSB)
                group += " · fein";
            uint target = selected->channelActsOn(n);
            if (target != QLCChannel::invalid())
                group += QString(" → %1").arg(target+1);
            auto row = new QTreeWidgetItem(preview, {QString("%1  %2").arg(++n).arg(ch->name()),
                                                   group, QString::number(ch->capabilities().size())});
            for (auto cap : ch->capabilities())
            {
                auto child = new QTreeWidgetItem(row, {QString("%1–%2   %3").arg(cap->min()).arg(cap->max()).arg(cap->name())});
                child->setFirstColumnSpanned(true);
                child->setToolTip(0, child->text(0));
            }
        }
    });
    auto refresh = [&] {
        pages->setCurrentIndex(source->currentIndex());
        pages->setFixedHeight(pages->currentWidget()->sizeHint().height() + 6);
        const bool quick = source->currentIndex() == 0;
        edit->setText(quick ? "Kanäle und Modi einrichten …" : "Profil bearbeiten …");
        save->setVisible(!quick);
        mode->setEnabled(!quick);
        preview->setVisible(!quick);
        mode->clear();
        if (quick)
            mode->addItem("Standard · Dimmer");
        else if (auto def = definition())
            for (auto m : def->modes())
                mode->addItem(QString("%1   ·   %2 DMX-Adressen").arg(m->name()).arg(m->channels().size()), m->name());
    };
    QObject::connect(source, &QComboBox::currentTextChanged, &dialog, refresh);
    QObject::connect(model, &QComboBox::currentTextChanged, &dialog, refresh);
    QObject::connect(maker, &QComboBox::currentTextChanged, &dialog, [=] {
        model->clear();
        auto models = cache->models(maker->currentText());
        models.sort(Qt::CaseInsensitive);
        model->addItems(models);
    });
    auto makers = cache->manufacturers();
    makers.sort(Qt::CaseInsensitive);
    maker->addItems(makers);
    refresh();
    auto old = fx ? fx->fixtureDef() : nullptr;
    if (old && !(old->manufacturer() == KXMLFixtureGeneric && old->model() == KXMLFixtureGeneric))
    {
        source->setCurrentIndex(1);
        maker->setCurrentIndex(maker->findText(old->manufacturer()));
        model->setCurrentIndex(model->findText(old->model()));
        mode->setCurrentIndex(mode->findData(fx->fixtureMode()->name()));
    }
    auto universe = new QSpinBox;
    universe->setRange(1, doc->inputOutputMap()->universesCount());
    auto address = new QSpinBox;
    address->setRange(1, 512);
    if (fx)
    {
        count->setValue(fx->channels());
        universe->setValue(fx->universe() + 1);
        address->setValue(fx->address() + 1);
    }
    else
    {
        for (uint i = 0; i < doc->inputOutputMap()->universesCount() * 512; ++i)
            if (doc->fixtureForAddress(i) == Fixture::invalidId())
            {
                universe->setValue(i / 512 + 1);
                address->setValue(i % 512 + 1);
                break;
            }
    }
    form->addRow("Universum", universe);
    form->addRow("DMX-Startadresse", address);
    auto error = new QLabel;
    error->setWordWrap(true);
    error->setTextFormat(Qt::PlainText);
    error->setStyleSheet("color:#ff997e");
    form->addRow(error);
    auto showDraft = [&](SchoolProfile::Draft profile, const QString &preferred) {
        draft = std::move(profile);
        summary->setText(draft->name() + " · " + QLCFixtureDef::typeToString(draft->type())
            + "\nWird als eigenes Profil in der Bibliothek gespeichert.");
        if (source->count() == 2)
            source->addItem("Eigenes Profil");
        if (source->currentIndex() == 2)
            refresh();
        else
            source->setCurrentIndex(2);
        if (mode->findData(preferred) >= 0)
            mode->setCurrentIndex(mode->findData(preferred));
        if (name->text().trimmed().isEmpty())
            name->setText(draft->model());
        error->clear();
    };
    auto quickProfile = [&]() -> SchoolProfile::Draft {
        QStringList labels;
        if (!names->toPlainText().trimmed().isEmpty())
        {
            labels = names->toPlainText().trimmed().split('\n');
            for (auto &label : labels)
                label = label.trimmed();
            if (labels.size() != count->value() || labels.contains("") || labels.removeDuplicates())
            {
                error->setText("Pro Kanal genau einen eindeutigen Namen eingeben.");
                return {};
            }
        }
        else
            for (int i = 1; i <= count->value(); ++i)
                labels << QString("Kanal %1").arg(i);
        return manualProfile(name->text().trimmed(), labels);
    };
    QObject::connect(importButton, &QPushButton::clicked, &dialog, [&] {
        auto path = QFileDialog::getOpenFileName(&dialog, "Fixture importieren", {}, "QLC+ (*.qxf *.QXF)");
        if (path.isEmpty())
            return;
        SchoolProfile::Draft loaded;
        const auto message = SchoolProfile::load(path, loaded);
        if (!message.isEmpty())
            return error->setText(message);
        showDraft(std::move(loaded), {});
    });
    QObject::connect(edit, &QPushButton::clicked, &dialog, [&] {
        auto def = definition();
        if (!def && source->currentIndex() != 0)
            return error->setText("Bitte ein Profil wählen.");
        auto copy = def ? SchoolProfile::Draft(new QLCFixtureDef(def)) : quickProfile();
        if (!copy)
            return;
        if (auto changed = SchoolProfile::edit(&dialog, std::move(copy)))
            showDraft(std::move(changed), mode->currentData().toString());
    });
    QObject::connect(save, &QPushButton::clicked, &dialog, [&] {
        auto def = definition();
        if (!def)
            return;
        QFileDialog file(&dialog, "Profil exportieren", {}, "QLC+ (*.qxf)");
        file.setAcceptMode(QFileDialog::AcceptSave);
        file.setDefaultSuffix("qxf");
        file.selectFile(QFileInfo(def->model()).fileName() + ".qxf");
        if (file.exec() == QDialog::Accepted && def->saveXML(file.selectedFiles().first()) != QFile::NoError)
            error->setText("Profil konnte nicht exportiert werden.");
    });
    auto buttons = new QDialogButtonBox;
    buttons->addButton("Abbrechen", QDialogButtonBox::RejectRole);
    buttons->addButton("Übernehmen", QDialogButtonBox::AcceptRole)->setObjectName("primary");
    form->addRow(buttons);
    QObject::connect(buttons, &QDialogButtonBox::rejected, &dialog, &QDialog::reject);
    QObject::connect(doc, &Doc::fixtureRemoved, &dialog, &QDialog::reject);
    QObject::connect(doc, &Doc::modeChanged, &dialog, &QDialog::reject);
    QObject::connect(buttons, &QDialogButtonBox::accepted, &dialog, [&] {
        const QString title = name->text().trimmed();
        if (title.isEmpty())
            return error->setText("Bitte einen Namen eingeben.");
        const bool fromLibrary = source->currentIndex() != 0;
        auto def = fromLibrary ? definition() : nullptr;
        auto selected = def ? def->mode(mode->currentData().toString()) : nullptr;
        if (fromLibrary && !selected)
            return error->setText("Bitte ein Modell mit gültigem Modus auswählen.");
        const int size = selected ? selected->channels().size() : count->value();
        if (!size || address->value() + size - 1 > 512)
            return error->setText("Das Fixture muss in ein Universum passen (1–512).");
        const uint start = (universe->value() - 1) * 512 + address->value() - 1;
        for (int i = 0; i < size; ++i)
        {
            auto other = doc->fixture(doc->fixtureForAddress(start + i));
            if (other && other != fx)
                return error->setText(QString("DMX %1 ist durch „%2“ belegt.").arg(address->value()+i).arg(other->name()));
        }
        const bool named = !fromLibrary && !names->toPlainText().trimmed().isEmpty();
        if (source->currentIndex() == 2 || named)
        {
            auto quick = named ? quickProfile() : SchoolProfile::Draft();
            if (named && !quick)
                return;
            def = SchoolProfile::store(cache, named ? quick : draft);
            if (!def)
                return error->setText("Das eigene Profil konnte nicht gespeichert werden.");
            selected = named ? def->modes().first() : def->mode(mode->currentData().toString());
        }
        auto item = fx ? fx : new Fixture(doc);
        const bool generic = old && old->manufacturer() == KXMLFixtureGeneric && old->model() == KXMLFixtureGeneric;
        const bool changed = selected ? selected != item->fixtureMode() : !generic || int(item->channels()) != size;
        if (fx && (changed || start != fx->universeAddress()))
            releaseChannels(fx);
        {
            QSignalBlocker block(item);
            item->setAddress(start % 512);
            item->setUniverse(start / 512);
            if (changed)
            {
                if (!selected)
                {
                    def = item->genericDimmerDef(size);
                    selected = item->genericDimmerMode(def, size);
                }
                item->setFixtureDefinition(def, selected);
            }
        }
        // Emit one change for the complete patch (including address-only edits).
        item->setName(title);
        if (!fx && !doc->addFixture(item))
        {
            delete item;
            return error->setText("Fixture konnte nicht angelegt werden.");
        }
        if (fx && changed)
            doc->updateFixtureChannelCapabilities(item->id(), item->forcedHTPChannels(), item->forcedLTPChannels());
        dialog.accept();
    });
    dialog.exec();
}

QPushButton *button(QBoxLayout *row, const QString &text, const QString &icon = {})
{
    auto b = new QPushButton(text);
    if (!icon.isEmpty())
    {
        b->setIcon(deskIcon(icon));
        b->setIconSize(QSize(19, 19));
    }
    row->addWidget(b);
    return b;
}

QByteArray ioConfiguration(InputOutputMap *io)
{
    QByteArray data;
    QXmlStreamWriter writer(&data);
    io->saveXML(&writer);
    return data;
}

// Display the same roles as UniverseItemWidget, with separate input and output symbols.
class UniverseRow final : public QStyledItemDelegate
{
public:
    using QStyledItemDelegate::QStyledItemDelegate;

    void paint(QPainter *p, const QStyleOptionViewItem &option, const QModelIndex &index) const override
    {
        p->save();
        const bool selected = option.state & QStyle::State_Selected;
        const auto row = option.rect.adjusted(0, 0, 0, -1);
        p->fillRect(row, selected ? QColor("#214743") : QColor("#222934"));
        if (selected)
            p->fillRect(row.left(), row.top(), 3, row.height(), QColor("#64e5ca"));

        const int nameWidth = qMin(160, row.width() / 4);
        const int column = (row.width() - nameWidth) / 2;
        const bool receiving = !index.data(Qt::DecorationRole).value<QIcon>().isNull();
        auto font = option.font;
        font.setBold(true);
        p->setFont(font);
        p->setPen(QColor("#edf1f7"));
        p->drawText(row.adjusted(12, 0, 0, 0), Qt::AlignVCenter | Qt::AlignLeft,
                    p->fontMetrics().elidedText(index.data().toString(), Qt::ElideRight, nameWidth - 20));

        font.setBold(false);
        font.setPixelSize(12);
        p->setFont(font);
        for (int i = 0; i < 2; ++i)
        {
            const int x = row.left() + nameWidth;
            const int y = row.center().y() + (i == 0 ? -10 : 10);
            if (i == 0 && receiving)
                p->fillRect(x - 2, y - 9, 20, 18, QColor("#14816e"));
            (i == 0 ? input : output).paint(p, x, y - 8, 16, 16);
            auto text = [&](int offset, int role, const QString &prefix) {
                auto value = index.data(Qt::UserRole + role).toString();
                if (value == "None" || value.isEmpty())
                    value = "–";
                p->setPen(QColor("#c1cfde"));
                p->drawText(QRect(x + offset, y - 10, column - 24, 20), Qt::AlignVCenter | Qt::AlignLeft,
                            p->fontMetrics().elidedText(prefix + value, Qt::ElideRight, column - 24));
            };
            text(22, i * 2 + 1, {});
            text(column, i * 2 + 2, i == 0 ? "Profil   " : "Feedback   ");
        }
        p->restore();
    }

private:
    const QIcon input = deskIcon("input");
    const QIcon output = deskIcon("output");
};

void addSettings(App &app, QHBoxLayout *bar)
{
    auto settings = button(bar, "Einstellungen", "settings");
    auto menu = new QMenu(settings);
    settings->setMenu(menu);
    settings->setObjectName("settings");
    auto configure = menu->addAction(deskIcon("patch"), "Ein- und Ausgänge …");

    // Reuse the application's singleton editor and its live plugin connections.
    auto dialog = new QDialog(&app);
    dialog->setWindowTitle("Einstellungen – Ein- und Ausgänge");
    dialog->resize(1140, 660);
    dialog->setStyleSheet(R"(
        QDialog, QWidget {background:#15191f; color:#edf1f7; font-size:14px;}
        QToolBar {border:none; spacing:5px;}
        QToolButton, QPushButton, QLineEdit, QComboBox, QTabBar::tab {
            background:#2a313c; border:1px solid #404957; border-radius:4px; padding:6px;}
        QTabBar::tab {padding:8px 18px; margin-right:4px;}
        QTabBar::tab:selected, QPushButton:default {background:#64e5ca; color:#102820;}
        QToolButton {qproperty-iconSize:22px 22px; padding:8px;}
        QToolButton:checked {background:#24514e; border-color:#64e5ca;}
        #m_configureButton {qproperty-icon:url(:/school/icons/settings.svg);}
        #m_hotplugButton {qproperty-icon:url(:/school/icons/plug.svg);}
        #m_addProfileButton {qproperty-icon:url(:/school/icons/add.svg);}
        #m_removeProfileButton {qproperty-icon:url(:/school/icons/minus.svg);}
        #m_editProfileButton {qproperty-icon:url(:/school/icons/edit.svg);}
        #m_audioPreviewButton {qproperty-icon:url(:/school/icons/play.svg);}
        QToolButton:hover, QPushButton:hover {background:#394553; color:white;}
        QTabWidget::pane {border:0;}
        QHeaderView::section {background:#29303b; color:#acb9c9; padding:5px; border:none;}
        QAbstractItemView, QTextBrowser {background:#202630; alternate-background-color:#252e39;
            selection-background-color:#24514e; selection-color:white; border:1px solid #303844;}
        QTreeWidget QHeaderView {qproperty-defaultSectionSize:76;}
        QTreeWidget::item {padding:4px 0;}
        QTreeWidget::indicator, QCheckBox::indicator {
            width:14px; height:14px; border:1px solid #8698aa; border-radius:3px; background:#15191f;}
        QTreeWidget::indicator:checked, QCheckBox::indicator:checked {
            image:url(:/school/icons/check.svg); background:#64e5ca; border-color:#64e5ca;}
        QSplitter::handle {background:#303844; margin:4px;}
        QScrollBar {background:#222934;}
        QScrollBar::handle {background:#445264; border-radius:3px;}
    )");
    auto layout = new QVBoxLayout(dialog);
    auto manager = InputOutputManager::instance();
    layout->addWidget(manager, 1);
    manager->findChild<QAction *>("addUniverse")->setIcon(deskIcon("add"));
    manager->findChild<QAction *>("deleteUniverse")->setIcon(deskIcon("minus"));
    auto universes = manager->findChild<QListWidget *>("universes");
    universes->setItemDelegate(new UniverseRow(universes));
    universes->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    manager->show();
    auto title = new QLabel("Ein- und Ausgänge");
    title->setStyleSheet("font-size:20px; font-weight:bold; color:#64e5ca; padding:6px;");
    layout->insertWidget(0, title);
    auto footer = new QHBoxLayout;
    layout->addLayout(footer);
    footer->addWidget(new QLabel("Änderungen wirken sofort. Zum Sichern das Projekt speichern."));
    footer->addStretch();
    auto close = button(footer, "Schließen");
    QObject::connect(close, &QPushButton::clicked, dialog, &QDialog::accept);

    auto doc = app.doc();
    QObject::connect(doc, &Doc::modeChanged, dialog, [=](Doc::Mode mode) {
        settings->setEnabled(mode == Doc::Design);
        if (mode != Doc::Design)
            dialog->close();
    });
    QObject::connect(configure, &QAction::triggered, dialog, [=] {
        // The editor applies patches immediately, including when closed with Esc.
        auto io = doc->inputOutputMap();
        const auto before = ioConfiguration(io);
        dialog->exec();
        if (before != ioConfiguration(io))
            doc->setModified();
    });
}

// Keep only value copies on the console. Fixtures may disappear before the
// queued rebuild runs, while the desk is still polling DMX.
struct DmxRange
{
    int low, high;
    QString name;
    QString text() const { return QString("%1–%2  %3").arg(low).arg(high).arg(name); }
};

QPushButton *rangeMenu(QVBoxLayout *column, const QLCChannel *ch, uint address)
{
    auto picker = new QPushButton;
    picker->setObjectName("range");
    picker->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Fixed);
    picker->setFixedHeight(32);
    column->addWidget(picker);
    if (!ch || ch->capabilities().isEmpty())
    {
        picker->setEnabled(false);
        picker->setText("–");
        return picker;
    }
    const bool maintenance = ch->group() == QLCChannel::Maintenance;
    auto menu = new QMenu(picker);
    picker->setMenu(menu);
    menu->addSection(ch->name() + " · Startwert setzen");
    for (auto cap : ch->capabilities())
    {
        DmxRange range{cap->min(), cap->max(), cap->name()};
        auto action = menu->addAction(range.text().replace("&", "&&"));
        action->setData(QPoint(range.low, range.high));
        action->setCheckable(true);
        QObject::connect(action, &QAction::triggered, picker, [=] {
            if (maintenance)
            {
                QPointer<QWidget> guard(picker);
                const auto answer = QMessageBox::question(picker, "Wartungskanal",
                    QString("DMX %1 setzen? Der Wert bleibt bis zur nächsten Änderung aktiv.\n%2")
                    .arg(range.low).arg(range.name), QMessageBox::Yes | QMessageBox::Cancel, QMessageBox::Cancel);
                if (!guard || answer != QMessageBox::Yes)
                    return;
            }
            SimpleDesk::instance()->setAbsoluteChannelValue(address, range.low);
        });
    }
    return picker;
}

void displayRange(QPushButton *picker, int value)
{
    if (!picker->menu())
        return;
    QString current = "–";
    for (auto action : picker->menu()->actions())
    {
        if (!action->isCheckable())
            continue;
        auto interval = action->data().toPoint();
        const bool active = value >= interval.x() && value <= interval.y();
        action->setChecked(active);
        if (active)
            current = action->text().replace("&&", "&");
    }
    picker->setToolTip(current);
    picker->setAccessibleName(current);
    picker->setText(current.section("  ", 0, 0));
}

class StripLabel final : public QLabel
{
public:
    explicit StripLabel(const QString &title) : QLabel(title), m_title(title) {}
protected:
    void resizeEvent(QResizeEvent *event) override
    {
        QLabel::resizeEvent(event);
        if (!m_title.isEmpty())
            setText(fontMetrics().elidedText(m_title, Qt::ElideRight, contentsRect().width()));
    }
private:
    const QString m_title;
};

QWidget *console(Doc *doc)
{
    auto page = new QWidget;
    auto io = doc->inputOutputMap();
    auto desk = SimpleDesk::instance();
    auto layout = new QVBoxLayout(page);
    auto bar = new QHBoxLayout;
    layout->addLayout(bar);
    auto universe = new QSpinBox;
    universe->setPrefix("Universum  ");
    universe->setRange(1, io->universesCount());
    bar->addWidget(universe);
    bar->addStretch();
    auto back = button(bar, {}, "left");
    back->setAccessibleName("Vorherige Bank");
    back->setToolTip(back->accessibleName());
    auto bank = new QComboBox;
    for (int i = 0; i < 512; i += bankSize)
        bank->addItem("DMX   " + number(i+1) + " – " + number(qMin(i+bankSize, 512)));
    bar->addWidget(bank);
    auto next = button(bar, {}, "right");
    next->setAccessibleName("Nächste Bank");
    next->setToolTip(next->accessibleName());
    bar->addStretch();
    auto reset = button(bar, "Bank freigeben", "reset");
    auto info = new QLabel;
    info->setObjectName("accent");
    info->setTextFormat(Qt::PlainText);
    info->setWordWrap(true);
    info->setMinimumHeight(36);
    info->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    layout->addWidget(info);
    auto strips = new QHBoxLayout;
    layout->addLayout(strips, 1);
    auto timer = new QTimer(page);
    auto rebuild = [=] {
        info->setText("Über das Menü am Fader einen Wertebereich auswählen.");
        info->setProperty("address", -1);
        QSignalBlocker block(universe);
        page->setEnabled(io->universesCount() > 0);
        universe->setMaximum(qMax(1, int(io->universesCount())));
        back->setEnabled(bank->currentIndex() > 0);
        next->setEnabled(bank->currentIndex()+1 < bank->count());
        while (auto child = strips->takeAt(0))
        {
            delete child->widget();
            delete child;
        }
        for (int i = 0; i <= bankSize; ++i)
        {
            const bool master = i == bankSize;
            const int channel = bank->currentIndex()*bankSize + i;
            const uint addr = (universe->value()-1)*512 + channel;
            auto panel = new QFrame;
            strips->addWidget(panel, 1);
            if (!master && channel >= 512)
                continue;
            panel->setObjectName(master ? "master" : "strip");
            auto column = new QVBoxLayout(panel);
            column->setContentsMargins(4,12,4,10);
            auto label = [=](QString text) {
                auto l = new StripLabel(text);
                l->setTextFormat(Qt::PlainText);
                l->setAlignment(Qt::AlignCenter);
                l->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
                l->setToolTip(text);
                column->addWidget(l);
                return l;
            };
            label(master ? "GM" : number(channel+1))->setObjectName("accent");
            auto fx = master ? nullptr : doc->fixture(doc->fixtureForAddress(addr));
            auto ch = fx ? fx->channel(fx->channelIndexForAddress(addr)) : nullptr;
            const auto title = fx ? fx->name() : QString();
            const auto role = ch ? ch->name() : QString("DMX");
            label(master ? "Grand" : fx ? title : "–");
            label(master ? "Master" : role);
            auto picker = rangeMenu(column, ch, addr);
            auto value = label("");
            value->setObjectName("level");
            auto fader = new QSlider(Qt::Vertical);
            fader->setAccessibleName(master ? "Grand Master" : QString("DMX %1").arg(channel+1));
            fader->setRange(0,255);
            fader->setMinimumHeight(155);
            fader->setTickPosition(QSlider::TicksBothSides);
            fader->setTickInterval(51);
            column->addWidget(fader, 1, Qt::AlignHCenter);
            auto describe = [=] {
                info->setProperty("address", master ? -2 : int(addr));
                auto description = master ? QString("Grand Master") :
                    QString("DMX %1   ·   %2%3").arg(number(channel+1), title.isEmpty() ? "" : title + "   ·   ", role);
                if (picker->menu())
                    description += "     |     " + picker->accessibleName();
                info->setText(description);
            };
            auto sync = [=] {
                if (fader->isSliderDown() || (!master && addr / 512 >= io->universesCount()))
                    return;
                int v = master ? io->grandMasterValue() : desk->getAbsoluteChannelValue(addr);
                QSignalBlocker block(fader);
                fader->setValue(v);
                value->setText(QString::number(v));
                displayRange(picker, v);
                if (!master && info->property("address").toInt() == int(addr))
                    describe();
            };
            sync();
            if (picker->menu())
            {
                QObject::connect(picker->menu(), &QMenu::aboutToShow, panel, describe);
                QObject::connect(picker->menu(), &QMenu::triggered, panel, sync, Qt::QueuedConnection);
            }
            QObject::connect(fader, &QSlider::sliderPressed, panel, describe);
            QObject::connect(timer, &QTimer::timeout, panel, [=] {
                if (page->isVisible())
                    sync();
            });
            QObject::connect(fader, &QSlider::valueChanged, panel, [=](int v) {
                value->setText(QString::number(v));
                displayRange(picker, v);
                describe();
                if (master)
                    io->setGrandMasterValue(v);
                else
                    desk->setAbsoluteChannelValue(addr, v);
            });
            auto zero = button(column, master ? "Full" : "0");
            QObject::connect(zero, &QPushButton::clicked, panel, [=] {
                describe();
                if (master)
                    io->setGrandMasterValue(255);
                else
                    desk->setAbsoluteChannelValue(addr, 0);
                sync();
            });
        }
    };
    QObject::connect(back, &QPushButton::clicked, page, [=]{ bank->setCurrentIndex(bank->currentIndex()-1); });
    QObject::connect(next, &QPushButton::clicked, page, [=]{ bank->setCurrentIndex(bank->currentIndex()+1); });
    QObject::connect(reset, &QPushButton::clicked, page, [=] {
        int start = bank->currentIndex()*bankSize;
        for (int i = start; i < qMin(start+bankSize,512); ++i)
            releaseChannel((universe->value()-1)*512+i);
    });
    QObject::connect(universe, QOverload<int>::of(&QSpinBox::valueChanged), page, rebuild);
    QObject::connect(bank, &QComboBox::currentTextChanged, page, rebuild);
    QObject::connect(io, &InputOutputMap::universeRemoved, page, rebuild, Qt::QueuedConnection);
    QObject::connect(io, &InputOutputMap::universeAdded, page, rebuild, Qt::QueuedConnection);
    auto refresh = new QTimer(page);
    refresh->setSingleShot(true);
    QObject::connect(refresh, &QTimer::timeout, page, rebuild);
    auto schedule = [=]{ refresh->start(0); };
    QObject::connect(doc, &Doc::fixtureAdded, page, schedule);
    QObject::connect(doc, &Doc::fixtureRemoved, page, schedule);
    QObject::connect(doc, &Doc::fixtureChanged, page, schedule);
    rebuild();
    timer->start(100);
    return page;
}

QWidget *fixtures(Doc *doc)
{
    auto page = new QWidget;
    auto layout = new QVBoxLayout(page);
    auto bar = new QHBoxLayout;
    layout->addLayout(bar);
    auto summary = new QLabel;
    bar->addWidget(summary);
    bar->addStretch();
    auto remove = button(bar, "Entfernen", "remove");
    auto edit = button(bar, "Bearbeiten", "edit");
    auto add = button(bar, "Fixture hinzufügen", "create");
    add->setObjectName("primary");
    auto table = new QTreeWidget;
    table->setHeaderLabels({"Universum", "DMX", "Name", "Modell", "Modus", "Kanäle"});
    table->setRootIsDecorated(false);
    table->setAlternatingRowColors(true);
    table->header()->setStretchLastSection(false);
    table->header()->setSectionResizeMode(QHeaderView::Stretch);
    layout->addWidget(table);
    auto selected = [=]() -> Fixture * {
        auto row = table->currentItem();
        return row ? doc->fixture(row->data(0, Qt::UserRole).toUInt()) : nullptr;
    };
    auto enable = [=] {
        add->setEnabled(doc->mode() == Doc::Design);
        edit->setEnabled(add->isEnabled() && selected());
        remove->setEnabled(edit->isEnabled());
    };
    auto reload = [=] {
        auto current = selected();
        table->clear();
        for (auto fx : doc->fixtures())
        {
            auto def = fx->fixtureDef();
            auto row = new QTreeWidgetItem(table, {number(fx->universe()+1), number(fx->address()+1),
                fx->name(), def ? def->model() : "Dimmer", fx->fixtureMode() ? fx->fixtureMode()->name() : "",
                QString::number(fx->channels())});
            row->setData(0, Qt::UserRole, fx->id());
            if (fx == current)
                table->setCurrentItem(row);
        }
        const int count = doc->fixturesCount();
        summary->setText(count == 0 ? "Noch keine Fixtures eingerichtet" :
                         count == 1 ? "1 Fixture" : QString("%1 Fixtures").arg(count));
        enable();
    };
    QObject::connect(add, &QPushButton::clicked, page, [=]{ editFixture(page, doc, nullptr); });
    QObject::connect(edit, &QPushButton::clicked, page, [=]{ editFixture(page, doc, selected()); });
    QObject::connect(table, &QTreeWidget::itemDoubleClicked, edit, &QPushButton::click);
    QObject::connect(remove, &QPushButton::clicked, page, [=] {
        auto fx = selected();
        if (!fx)
            return;
        auto id = fx->id();
        if (QMessageBox::question(page, "Fixture entfernen", "„" + fx->name() + "“ entfernen?",
                                  QMessageBox::Yes | QMessageBox::No, QMessageBox::No) == QMessageBox::Yes
            && doc->fixture(id) == fx && doc->mode() == Doc::Design)
        {
            releaseChannels(fx);
            doc->deleteFixture(id);
        }
    });
    QObject::connect(table, &QTreeWidget::currentItemChanged, page, enable);
    QObject::connect(doc, &Doc::modeChanged, page, enable);
    auto timer = new QTimer(page);
    timer->setSingleShot(true);
    QObject::connect(timer, &QTimer::timeout, page, reload);
    auto schedule = [=]{ timer->start(0); };
    QObject::connect(doc, &Doc::fixtureAdded, page, schedule);
    QObject::connect(doc, &Doc::fixtureRemoved, page, schedule);
    QObject::connect(doc, &Doc::fixtureChanged, page, schedule);
    reload();
    return page;
}
}

void installSchoolDesk(App &app)
{
    auto translation = new QTranslator(&app);
    if (translation->load(":/school/editor.qm"))
        QCoreApplication::installTranslator(translation);
    auto original = app.takeCentralWidget();
    original->setParent(&app);
    original->hide();
    for (auto toolbar : app.findChildren<QToolBar *>(QString(), Qt::FindDirectChildrenOnly))
        toolbar->hide();
    auto root = new QWidget;
    app.setCentralWidget(root);
    auto layout = new QVBoxLayout(root);
    layout->setContentsMargins(20,16,20,16);
    layout->setSpacing(16);
    auto bar = new QHBoxLayout;
    layout->addLayout(bar);
    auto logo = new QLabel("QLC+");
    logo->setObjectName("logo");
    bar->addWidget(logo);
    bar->addSpacing(20);
    auto tabs = new QTabWidget;
    tabs->setIconSize(QSize(21, 21));
    tabs->addTab(fixtures(app.doc()), deskIcon("fixture"), "Fixtures");
    tabs->addTab(console(app.doc()), deskIcon("console"), "Konsole");
    layout->addWidget(tabs);
    auto open = button(bar, "Öffnen", "open");
    auto save = button(bar, "Speichern", "save");
    auto saveAs = button(bar, "Speichern unter …", "save-as");
    QObject::connect(open, &QPushButton::clicked, &app, &App::slotFileOpen);
    QObject::connect(save, &QPushButton::clicked, &app, &App::slotFileSave);
    QObject::connect(saveAs, &QPushButton::clicked, &app, &App::slotFileSaveAs);
    bar->addStretch();
    addSettings(app, bar);
    auto design = button(bar, "Bearbeitung aktivieren", "edit");
    design->hide();
    QObject::connect(design, &QPushButton::clicked, &app, &App::slotModeDesign);
    QObject::connect(app.doc(), &Doc::modeChanged, root, [=](Doc::Mode mode) {
        design->setVisible(mode == Doc::Operate);
        open->setEnabled(mode == Doc::Design);
    });
    auto blackout = button(bar, "BLACKOUT", "blackout");
    blackout->setObjectName("blackout");
    blackout->setCheckable(true);
    auto io = app.doc()->inputOutputMap();
    blackout->setChecked(io->blackout());
    QObject::connect(blackout, &QPushButton::clicked, &app, &App::slotControlBlackout);
    QObject::connect(io, &InputOutputMap::blackoutChanged, blackout, &QPushButton::setChecked);
    root->setStyleSheet(R"(
        QWidget {background:#15191f; color:#edf1f7; font-size:14px;}
        QLabel {background:transparent;}
        #logo {font-size:24px; font-weight:bold; color:#64e5ca;}
        QPushButton, QComboBox, QSpinBox, QLineEdit, QPlainTextEdit, QTabBar::tab {
            background:#2a313c; border:1px solid #404957; border-radius:5px; padding:8px 12px;}
        QSpinBox::up-button, QSpinBox::down-button {width:20px; background:#445264;}
        QSpinBox::up-arrow {image:url(:/school/icons/up.svg); width:15px; height:15px;}
        QSpinBox::down-arrow, QComboBox::down-arrow {
            image:url(:/school/icons/down.svg); width:15px; height:15px;}
        QComboBox::drop-down {width:23px; border:0;}
        QPushButton::menu-indicator {image:url(:/school/icons/down.svg);
            width:15px; height:15px; subcontrol-position:right center; right:5px;}
        #settings {padding-right:24px;}
        QMenu {background:#232b35; border:1px solid #404957; padding:4px;}
        QMenu::item {padding:9px 16px 9px 34px;}
        QMenu::item:selected {background:#24514e;}
        QPushButton:hover, QTabBar::tab:hover {background:#394553;}
        QPushButton:disabled {color:#86909e;}
        QTabBar::tab:selected {background:#214743; color:#e4fffa; border-color:#64e5ca; font-weight:bold;}
        #primary {background:#64e5ca; color:#102820; font-weight:bold;}
        #blackout {color:#ff807f; border-color:#be5558; font-weight:bold;}
        #blackout:checked {background:#9e252e; color:white;}
        QTabBar::tab {min-width:118px; margin-right:6px;}
        QTabWidget::pane {border:0; padding-top:8px;}
        QHeaderView::section {background:#29303b; color:#acb9c9; padding:12px; border:none;}
        QTreeWidget {alternate-background-color:#202630; border:1px solid #303844;}
        QTreeWidget::item {padding:10px;}
        QTreeWidget::item:selected {background:#24514e; color:white;}
        #range {font-size:11px; padding:2px 12px 2px 1px; color:#88ebd9;}
        #range::menu-indicator {right:1px; width:12px;}
        #range:disabled {background:transparent; color:#586777; border:none;}
        #strip, #master {background:#222934; border-radius:7px;}
        #master {background:#3e3327;}
        #accent {color:#64e5ca; font-weight:bold;}
        #level {font-size:20px; font-weight:bold;}
        QSlider {background:transparent; min-width:44px;}
        QSlider::groove:vertical {width:6px; background:#0b0f14; border-radius:3px;}
        QSlider::add-page:vertical {background:#45cbb2;}
        QSlider::handle:vertical {height:23px; margin:0 -14px; border-radius:4px;
            background:qlineargradient(x1:0,y1:0,x2:0,y2:1,stop:0 #f3f6fa,stop:0.45 #aeb9c4,stop:0.5 #26303a,stop:0.56 #aeb9c4,stop:1 #768390);}
        #master QSlider::add-page:vertical {background:#ffbc61;}
    )");
}

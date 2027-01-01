// SPDX-License-Identifier: Apache-2.0
#include <QtTest>
#include <QMessageBox>
#include <QPushButton>
#include "editchannel.h"
#include "qlccapability.h"
#include "rangebar.h"

class RangeBarTest : public QObject
{
    Q_OBJECT
    static QPoint point(RangeBar *bar, int value)
    {
        return QPoint(12+qRound(value*(bar->width()-24)/256.0),40);
    }

private slots:
    void splitMoveMerge()
    {
        QLCChannel channel;
        channel.addCapability(new QLCCapability(0,7,"Off"));
        channel.addCapability(new QLCCapability(8,134,"Dim"));
        channel.addCapability(new QLCCapability(135,255,"Open"));
        EditChannel editor(nullptr, &channel);
        editor.resize(930,740);
        editor.show();
        auto bar = editor.findChild<RangeBar *>();
        QVERIFY(bar && bar->isEnabled());
        auto table = editor.m_capabilityList;
        QTest::mouseClick(bar,Qt::LeftButton,{},point(bar,70));
        auto ranges = editor.channel()->capabilities();
        QCOMPARE(int(ranges.size()),4);
        QCOMPARE(int(ranges[1]->max()),69);
        QCOMPARE(int(ranges[2]->min()),70);
        table->item(2,2)->setText("Pulse");
        QTest::mousePress(bar,Qt::LeftButton,{},point(bar,70));
        QTest::mouseRelease(bar,Qt::LeftButton,{},point(bar,240));
        QCOMPARE(int(ranges[2]->min()),134);
        QCOMPARE(int(ranges[1]->max()),133);
        QTest::keyClick(bar,Qt::Key_Left);
        QCOMPARE(table->item(1,1)->text().toInt(),132);
        QCOMPARE(table->item(2,0)->text().toInt(),133);
        QTimer::singleShot(0, [] {
            auto box = qobject_cast<QMessageBox *>(QApplication::activeModalWidget());
            QVERIFY(box);
            for (auto button : box->buttons())
                if (button->text()=="Keep right")
                {
                    button->click();
                    return;
                }
            box->reject();
        });
        QTest::keyClick(bar,Qt::Key_Delete);
        ranges = editor.channel()->capabilities();
        QCOMPARE(int(ranges.size()),3);
        QCOMPARE(ranges[1]->name(),QString("Pulse"));
        QCOMPARE(int(ranges[1]->min()),8);
        QCOMPARE(int(ranges[1]->max()),134);
        QCOMPARE(channel.capabilities().at(1)->name(),QString("Dim"));
    }

    void tableAndGaps()
    {
        QLCChannel channel;
        channel.addCapability(new QLCCapability(0,49,"A"));
        channel.addCapability(new QLCCapability(80,255,"B"));
        EditChannel editor(nullptr,&channel);
        editor.show();
        auto bar = editor.findChild<RangeBar *>();
        QVERIFY(bar);
        auto table = editor.m_capabilityList;
        table->item(0,1)->setText("80");
        QVERIFY(!bar->isEnabled());
        table->item(0,1)->setText("49");
        QVERIFY(bar->isEnabled());
        QTest::mouseClick(bar,Qt::LeftButton,{},point(bar,65));
        const auto ranges = editor.channel()->capabilities();
        QCOMPARE(int(ranges.size()),3);
        QCOMPARE(int(ranges[1]->min()),50);
        QCOMPARE(int(ranges[1]->max()),79);
    }

    void freshChannel()
    {
        EditChannel editor(nullptr);
        editor.show();
        auto bar = editor.findChild<RangeBar *>();
        QVERIFY(bar);
        QTest::mouseClick(bar,Qt::LeftButton,{},point(bar,128));
        auto ranges = editor.channel()->capabilities();
        QCOMPARE(int(ranges.size()),2);
        QCOMPARE(int(ranges[0]->max()),127);
        QCOMPARE(int(ranges[1]->min()),128);
        QCOMPARE(int(ranges[1]->max()),255);
    }
};
QTEST_MAIN(RangeBarTest)
#include "rangebar_test.moc"

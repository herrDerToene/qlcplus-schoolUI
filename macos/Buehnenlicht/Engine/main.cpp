// SPDX-License-Identifier: Apache-2.0
#include <QCoreApplication>
#include <QDirIterator>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <cstdio>
#include "qlcfixturedef.h"
#include "qlcfixturemode.h"
#include "qlcchannel.h"
#include "grandmaster.h"
#include "universe.h"

static int catalogue(const QString &folder, const QString &out)
{
    QDirIterator files(folder, {"*.qxf"}, QDir::Files, QDirIterator::Subdirectories);
    QJsonArray rows;
    while (files.hasNext()) {
        QLCFixtureDef def;
        if (def.loadXML(files.next()) != QFile::NoError) continue;
        for (auto *mode : def.modes()) {
            QString roles;
            for (auto *c : mode->channels()) {
                char role = '-';
                if (c && c->group() == QLCChannel::Intensity &&
                    c->controlByte() == QLCChannel::MSB && c->capabilities().size() <= 1) {
                    switch (c->colour()) {
                    case QLCChannel::NoColour: role = 'D'; break;
                    case QLCChannel::Red: role = 'R'; break;
                    case QLCChannel::Green: role = 'G'; break;
                    case QLCChannel::Blue: role = 'B'; break;
                    case QLCChannel::White: role = 'W'; break;
                    case QLCChannel::Amber: role = 'A'; break;
                    default: break;
                    }
                }
                roles += QLatin1Char(role);
            }
            if (!roles.isEmpty() && roles.size() <= 512)
                rows.append(QJsonObject{{"model", def.manufacturer()+" "+def.model()},
                                        {"mode",mode->name()}, {"roles",roles}});
        }
    }
    QFile file(out);
    if (rows.size() < 100 || !file.open(QIODevice::WriteOnly)) return 1;
    qInfo("QLC+ catalogue: %lld modes", static_cast<long long>(rows.size()));
    auto bytes = QJsonDocument(rows).toJson(QJsonDocument::Compact);
    return file.write(bytes) == bytes.size() ? 0 : 1;
}

int main(int argc, char **argv)
{
    QCoreApplication app(argc, argv);
    if (argc == 3) return catalogue(app.arguments()[1], app.arguments()[2]);
    // Pipe protocol: master byte, 512 absolute intensities; reply is post-GM DMX.
    GrandMaster master;
    master.setValueMode(GrandMaster::Reduce);
    master.setChannelMode(GrandMaster::AllChannels);
    Universe universe(0, &master);
    unsigned char frame[513];
    while (std::fread(frame, 1, sizeof frame, stdin) == sizeof frame) {
        master.setValue(frame[0]);
        for (int i=0; i<512; ++i) universe.write(i, frame[i+1], true);
        if (std::fwrite(universe.postGMValues()->constData(),1,512,stdout)!=512 ||
            std::fflush(stdout)!=0) return 2;
    }
    return 0;
}

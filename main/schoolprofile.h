// SPDX-License-Identifier: Apache-2.0
#pragma once
#include <memory>
#include "qlcfixturedef.h"

class QWidget;
class QLCFixtureDefCache;
namespace SchoolProfile {
using Draft = std::unique_ptr<QLCFixtureDef>;
QString load(const QString &path, Draft &result);
Draft edit(QWidget *parent, Draft draft, QString &mode, const QString &channel, int address);
QLCFixtureDef *store(QLCFixtureDefCache *cache, Draft &draft);
}

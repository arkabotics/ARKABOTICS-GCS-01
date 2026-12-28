#pragma once

#include <QtCore/QObject>
#include <QtQuick/QQuickItem>

namespace gcs
{
class MapBackend final : public QObject
{
    Q_OBJECT
public:
    Q_INVOKABLE QQuickItem* open(QQuickItem* parent, bool detailed);
};
int reportMapBackend();
} // namespace gcs

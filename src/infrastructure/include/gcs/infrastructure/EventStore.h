#pragma once
#include <QtCore/QString>
#include <gcs/contracts/Events.h>
namespace gcs
{
[[nodiscard]] EventStore localEvents(QString directory);
} // namespace gcs

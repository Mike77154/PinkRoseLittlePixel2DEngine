#include "pbb2d_events.h"

const char *pbb2d_event_name(int event_type)
{
    switch (event_type) {
    case PBB2D_EVENT_NONE:
        return "none";
    case PBB2D_EVENT_SPAWN:
        return "spawn";
    case PBB2D_EVENT_UPDATE:
        return "update";
    case PBB2D_EVENT_WORLD_HIT:
        return "world_hit";
    case PBB2D_EVENT_OBJECT_HIT:
        return "object_hit";
    case PBB2D_EVENT_EXPIRE:
        return "expire";
    case PBB2D_EVENT_RELEASE:
        return "release";
    case PBB2D_EVENT_SPLIT:
        return "split";
    case PBB2D_EVENT_BOUNCE:
        return "bounce";
    case PBB2D_EVENT_PIERCE:
        return "pierce";
    case PBB2D_EVENT_EXPLODE:
        return "explode";
    case PBB2D_EVENT_TRANSFORM:
        return "transform";
    case PBB2D_EVENT_CUSTOM:
        return "custom";
    default:
        return "unknown";
    }
}

const char *pbb2d_event_severity_name(int severity)
{
    switch (severity) {
    case PBB2D_EVENT_SEVERITY_NONE:
        return "none";
    case PBB2D_EVENT_SEVERITY_DEBUG:
        return "debug";
    case PBB2D_EVENT_SEVERITY_INFO:
        return "info";
    case PBB2D_EVENT_SEVERITY_IMPORTANT:
        return "important";
    case PBB2D_EVENT_SEVERITY_CRITICAL:
        return "critical";
    default:
        return "unknown";
    }
}

int pbb2d_event_default_severity(int event_type)
{
    switch (event_type) {
    case PBB2D_EVENT_UPDATE:
        return PBB2D_EVENT_SEVERITY_DEBUG;
    case PBB2D_EVENT_SPAWN:
    case PBB2D_EVENT_EXPIRE:
    case PBB2D_EVENT_RELEASE:
        return PBB2D_EVENT_SEVERITY_INFO;
    case PBB2D_EVENT_WORLD_HIT:
    case PBB2D_EVENT_OBJECT_HIT:
    case PBB2D_EVENT_BOUNCE:
    case PBB2D_EVENT_PIERCE:
        return PBB2D_EVENT_SEVERITY_IMPORTANT;
    case PBB2D_EVENT_SPLIT:
    case PBB2D_EVENT_EXPLODE:
    case PBB2D_EVENT_TRANSFORM:
    case PBB2D_EVENT_CUSTOM:
        return PBB2D_EVENT_SEVERITY_CRITICAL;
    case PBB2D_EVENT_NONE:
    default:
        return PBB2D_EVENT_SEVERITY_NONE;
    }
}

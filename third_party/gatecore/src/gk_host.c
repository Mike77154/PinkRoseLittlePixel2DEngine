#include "gk_host.h"
#include "gk_common.h"

void gk_host_init(GK_Host *host)
{
    if (host == 0) return;
    gk_zero(host, sizeof(*host));
}

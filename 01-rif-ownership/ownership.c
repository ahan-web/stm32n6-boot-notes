/* Host model. The CPU runs the loaders. A fictional engine issues the request. */
#include <stdbool.h>
#include <stdio.h>

enum compartment { UNASSIGNED, WORKER, GUEST };  /* Labels, never HAL masks. */

struct master {
    enum compartment cid;
    bool secure;
    bool privileged;
};

struct peripheral {
    bool secure_only;
    bool privileged_only;
};

struct policy {
    struct master engine;
    struct peripheral mailbox;
};

/* RIFSC analogies in the STM32N6 HAL, v1.4.0
 * https://github.com/STMicroelectronics/stm32n6xx-hal-driver/blob/v1.4.0/Src/stm32n6xx_hal_rif.c
 * HAL_RIF_RIMC_ConfigMasterAttributes uses MasterCID and SecPriv.
 * HAL_RIF_RISC_SetSlaveSecureAttributes takes a target index and SecPriv.
 * Neither sets up a RISAF memory region. Reset state and retention on a
 * physical device are unverified here. The model starts with no policy.
 */
static void ssbl_configure(struct policy *p)
{
    p->engine = (struct master){ .cid = WORKER, .secure = true, .privileged = true };
    p->mailbox = (struct peripheral){ .secure_only = true, .privileged_only = true };
}

/* Software checks the expected compartment and rejects an incomplete policy.
 * The fictional peripheral checks only security and privilege on the request.
 */
static bool can_submit(struct policy p)
{
    if (p.engine.cid != WORKER || !p.mailbox.secure_only || !p.mailbox.privileged_only)
        return false;

    return p.engine.secure && p.engine.privileged;
}

static int check(const char *step, struct policy p, bool expected)
{
    const bool allowed = can_submit(p);
    printf("%-30s %s%s\n", step, allowed ? "ALLOW" : "DENY",
           allowed == expected ? "" : " (unexpected)");
    return allowed == expected ? 0 : 1;
}

int main(void)
{
    struct policy boot = {0};
    int failures = check("FSBL / before setup", boot, false);

    ssbl_configure(&boot);
    failures += check("SSBL / first use", boot, true);
    failures += check("App / inherited policy", boot, true);

    /* Each fault affects a separate copy of the handoff. */
    struct policy fault = boot;
    fault.mailbox = (struct peripheral){0};
    failures += check("App / missing target policy", fault, false);

    fault = boot;
    fault.engine.cid = GUEST;
    failures += check("App / wrong compartment", fault, false);

    fault = boot;
    fault.engine.secure = false;
    failures += check("App / nonsecure request", fault, false);

    fault = boot;
    fault.engine.privileged = false;
    failures += check("App / unprivileged request", fault, false);

    return failures == 0 ? 0 : 1;
}

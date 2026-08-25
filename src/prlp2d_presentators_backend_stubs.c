/* Optional presentators backends not linked in the default Win32-GDI build. */
#include "presentators/pr_presenter.h"
#include "pr_internal.h"
const PR_BackendOps *pr_backend_ops_win32_gl(void) { return pr_backend_ops_null(); }
const PR_BackendOps *pr_backend_ops_win32_dx9(void) { return pr_backend_ops_null(); }
const PR_BackendOps *pr_backend_ops_win32_d3d11(void) { return pr_backend_ops_null(); }
const PR_BackendOps *pr_backend_ops_vulkan(void) { return pr_backend_ops_null(); }

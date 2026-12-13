#ifndef __QFR_MACROS_H__
#define __QFR_MACROS_H__

// Discard the result of @p expr, marking that ignoring a [[nodiscard]] return
// is intentional.
#define QFR_IGNORE_RESULT(expr) ((void)(expr))

#endif // __QFR_MACROS_H__

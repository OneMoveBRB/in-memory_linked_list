#ifndef IMLIST_DEBUG_H
#define IMLIST_DEBUG_H

#include <imlist/imlist.h>

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

bool IMListVerify(const IMList* list);
int  IMListWriteDot(const IMList* list, const char* file_name);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* IMLIST_DEBUG_H */

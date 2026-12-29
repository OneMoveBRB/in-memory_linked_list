#ifndef IN_MEMORY_LIST_DEBUG_H
#define IN_MEMORY_LIST_DEBUG_H

#include "in_memory_list.h"

#ifdef __cplusplus
extern "C" {
#endif /* __cplusplus */

bool IMListVerify(const IMList* list);
int  IMListWriteDot(const IMList* list, const char* file_name);

#ifdef __cplusplus
}
#endif /* __cplusplus */

#endif /* IN_MEMORY_LIST_DEBUG_H */

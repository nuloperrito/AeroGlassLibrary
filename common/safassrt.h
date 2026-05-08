#ifndef __SAFASSRT_H__
#define __SAFASSRT_H__

#include <assert.h>

#ifndef ASSERT 
#define  ASSERT assert
#endif // ASSERT 

#ifndef VERIFY 
#ifdef _DEBUG
#define VERIFY(f) assert(f)
#else
#define VERIFY(f) ((void)(f))
#endif
#endif

#endif

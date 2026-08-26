#ifndef __MESSAGE_LOOP_H__
#define __MESSAGE_LOOP_H__
#pragma once
#include <memory>
#include "include/cef_task.h"
#include "include/base/cef_bind.h"

namespace Browser {

struct DeleteOnMainThread {
  template <typename T>
  static void Destruct(const T* x) {
    if (CefCurrentlyOn(TID_UI)) {
      delete x;
    } else {
      CefPostTask(TID_UI, base::BindOnce(&DeleteOnMainThread::Destruct<T>, base::Unretained(x)));
    }
  }
};

}  // namespace Browser

#endif

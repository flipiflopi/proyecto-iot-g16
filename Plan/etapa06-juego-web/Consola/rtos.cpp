#include "rtos.h"

namespace Rtos {
  EventGroupHandle_t eventos = nullptr;

  void iniciar() {
    if (!eventos) eventos = xEventGroupCreate();
  }

  void avisar(EventBits_t bits) {
    if (eventos) xEventGroupSetBits(eventos, bits);
  }
}

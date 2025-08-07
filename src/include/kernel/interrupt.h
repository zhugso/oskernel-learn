#pragma once
#include "stdint.h"

void interrupt_init(void);

void set_interrupt_handler(uint8_t vector_no, void (*function)(uint8_t));

void pic_send_eoi(uint8_t vector_no);

bool intr_get_status(void);

bool intr_set_status(bool status);
#ifndef ULT_H
#define ULT_H

void GPIO_ULT_INPUT_Init(void);
void GPIO_ULT_OUTPUT_Init(void);
void GPIO_ULT_INPUT_DeInit(void);
void GPIO_ULT_OUTPUT_DeInit(void);
uint16_t ULT_test(void);
uint16_t ult_test_temp();
uint8_t check_ult_connect(void);
#endif


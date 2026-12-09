#include <string.h>   // стандартная библиотека C: memcpy
#include "ei_main.h"  // моё: объявления выше
#include "edge-impulse-sdk/classifier/ei_run_classifier.h"  // Edge Impulse: run_classifier

/* ===== БЛОК 1. Память: окно и последний результат ===== */
static float window[EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE];  // 372 числа
static size_t filled = 0;                                  // сколько уже набрано
static ei_impulse_result_t result;                         // Edge Impulse: здесь лежат 4 вероятности

/* ===== БЛОК 3. Модель: DSP + нейросеть ===== */
static int get_data(size_t offset, size_t length, float *out)  // модель забирает числа из окна
{
  memcpy(out, window + offset, length * sizeof(float));
  return 0;
}

static int classify(void)
{
  signal_t signal;                                          // Edge Impulse: откуда брать данные
  signal.total_length = EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE;
  signal.get_data = &get_data;
  if (run_classifier(&signal, &result, false) != EI_IMPULSE_OK) return -1;
  return 1;
}

/* ===== БЛОК 2. Приём замера ===== */
int ei_add_sample(float x, float y, float z)
{
  window[filled++] = x;
  window[filled++] = y;
  window[filled++] = z;
  if (filled < EI_CLASSIFIER_DSP_INPUT_FRAME_SIZE) return 0;  // окно не полное
  filled = 0;
  return classify();                                           // окно полное → модель
}

/* ===== БЛОК 4. Отдать результат в main.c ===== */
int ei_label_count(void)    { return EI_CLASSIFIER_LABEL_COUNT; }
const char *ei_label(int i) { return result.classification[i].label; }
float ei_value(int i)       { return result.classification[i].value; }

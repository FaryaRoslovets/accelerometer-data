#ifndef EI_MAIN_H
#define EI_MAIN_H

#ifdef __cplusplus
extern "C" {
#endif

int ei_add_sample(float x, float y, float z); // принять замер: 0 = окно ещё не полное, 1 = результат готов, -1 = ошибка модели
int ei_label_count(void);                     // сколько жестов (4)
const char *ei_label(int i);                  // название жеста номер i
float ei_value(int i);                        // вероятность жеста номер i

#ifdef __cplusplus
}
#endif

#endif

#ifndef SIM_RF_H
#define SIM_RF_H
#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
typedef enum {RF_ANTENNA, RF_FILTER, RF_CABLE, RF_OPEN, RF_SHORT, RF_LOAD, RF_FILE} rf_model_t;
typedef struct {double f;float s[4];} rf_point_t;
typedef struct {rf_point_t *points;size_t count;int ports;} rf_file_t;
bool rf_load(rf_file_t *file,const char *path);
void rf_sample(rf_model_t model,const rf_file_t *file,double f,double f0,double resistance,float out[4]);
const char *rf_name(rf_model_t model);
#endif

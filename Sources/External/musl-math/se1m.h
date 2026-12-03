/* The engine's portable libm: musl's sin, cos, tan, asin, acos, atan, atan2, exp,
   log and pow, built from source on every platform, so gameplay gets the same bits
   from them everywhere (the C libraries differ in the last bit). See README.md. */
#ifndef SE1M_H
#define SE1M_H

#ifdef __cplusplus
extern "C" {
#endif

double se1m_sin(double x);
double se1m_cos(double x);
double se1m_tan(double x);
double se1m_asin(double x);
double se1m_acos(double x);
double se1m_atan(double x);
double se1m_atan2(double y, double x);
double se1m_exp(double x);
double se1m_log(double x);
double se1m_pow(double x, double y);

#ifdef __cplusplus
}
#endif

#endif

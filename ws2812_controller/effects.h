#pragma once
#include <stdint.h>

// Effect functions. dtMs = time since last frame in milliseconds.
// Функции эффектов. dtMs = время с прошлого кадра в миллисекундах.
void effectSolid(float dtMs);
void effectPendulum(float dtMs);
void effectBreath(float dtMs);
void effectWave(float dtMs);
void effectCenterPulse(float dtMs);
void effectColorWave(float dtMs);
void effectSpectrum(float dtMs);
void effectFire(float dtMs);
void effectMatrix(float dtMs);
void effectPlasma(float dtMs);
void effectFireflies(float dtMs);
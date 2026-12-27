#pragma once

#include <ddv_types.h>

void DDV_ProgressBarStart(void);
void DDV_ProgressBarUpdate(usize current, usize total);
void DDV_ProgressBarStop(usize total);
void DDV_ProgressBarCancel(void);

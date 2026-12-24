void Asri_VadSetCalibrationFrames(int setting, volatile int *state)
{
    state[1] = setting;
    state[2] = state[1];
}

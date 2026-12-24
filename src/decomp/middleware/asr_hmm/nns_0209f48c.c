extern void Asri_SetGraphDirtyFlag(unsigned char *work);

void Asri_MarkGraphDirty(unsigned char *work) {
    void (*fn)(unsigned char *) = Asri_SetGraphDirtyFlag;
    fn(work);
}

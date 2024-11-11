#include <gpac/internal/isomedia_dev.h>

#ifndef GPAC_DISABLE_ISOM

GF_Err stbl_findEntryForTime(GF_SampleTableBox *stbl, u64 DTS, u8 useCTS, u32 *sampleNumber, u32 *prevSampleNumber)
{
    u32 i, j, curSampNum, count;
    s32 CTSOffset;
    u64 curDTS;
    GF_SttsEntry *ent;
    
    if (!stbl || !sampleNumber || !prevSampleNumber) return GF_BAD_PARAM;
    
    *sampleNumber = 0;
    *prevSampleNumber = 0;

    if (!stbl->TimeToSample) return GF_ISOM_INVALID_FILE;

    i = 0;
    curDTS = stbl->TimeToSample->r_CurrentDTS = 0;
    curSampNum = stbl->TimeToSample->r_FirstSampleInEntry = 1;
    stbl->TimeToSample->r_currentEntryIndex = 0;

    count = stbl->TimeToSample->nb_entries;
    for (; i<count; i++) {
        if (i >= stbl->TimeToSample->nb_entries) return GF_ISOM_INVALID_FILE;
        
        ent = &stbl->TimeToSample->entries[i];
        CTSOffset = 0;
        
        for (j=0; j<ent->sampleCount; j++) {
            if (curDTS + CTSOffset >= DTS) goto entry_found;
            curSampNum++;
            curDTS += ent->sampleDelta;
        }
        
        stbl->TimeToSample->r_CurrentDTS += (u64)ent->sampleCount * ent->sampleDelta;
        stbl->TimeToSample->r_currentEntryIndex++;
        stbl->TimeToSample->r_FirstSampleInEntry += ent->sampleCount;
    }
    return GF_OK;

entry_found:
    if (curDTS + CTSOffset == DTS) {
        *sampleNumber = curSampNum;
    }
    else if (curDTS == DTS) {
        *sampleNumber = curSampNum;
    } else {
        *prevSampleNumber = (curSampNum > 1) ? curSampNum - 1 : 1;
    }
    return GF_OK;
}

GF_Err stbl_GetSampleSize(GF_SampleSizeBox *stsz, u32 SampleNumber, u32 *Size)
{
    if (!stsz || !SampleNumber || !Size || (SampleNumber > stsz->sampleCount))
        return GF_BAD_PARAM;

    if (stsz->sampleSize && (stsz->type != GF_ISOM_BOX_TYPE_STZ2)) {
        *Size = stsz->sampleSize;
    } else if (stsz->sizes) {
        *Size = stsz->sizes[SampleNumber - 1];
    } else {
        *Size = 0;
    }
    return GF_OK;
}

GF_Err stbl_GetSampleCTS(GF_CompositionOffsetBox *ctts, u32 SampleNumber, s32 *CTSoffset)
{
    u32 i;

    if (!ctts || !SampleNumber || !CTSoffset) return GF_BAD_PARAM;

    *CTSoffset = 0;

    for (i=0; i<ctts->nb_entries; i++) {
        if (SampleNumber < ctts->r_FirstSampleInEntry + ctts->entries[i].sampleCount) {
            *CTSoffset = ctts->entries[i].decodingOffset;
            return GF_OK;
        }
        ctts->r_FirstSampleInEntry += ctts->entries[i].sampleCount;
    }

    return GF_OK;
}

GF_Err stbl_GetSampleDTS_and_Duration(GF_TimeToSampleBox *stts, u32 SampleNumber, u64 *DTS, u32 *duration)
{
    u32 i, j, count;
    GF_SttsEntry *ent;

    if (!stts || !SampleNumber || !DTS) return GF_BAD_PARAM;

    *DTS = 0;
    if (duration) *duration = 0;

    count = stts->nb_entries;
    for (i=0; i<count; i++) {
        ent = &stts->entries[i];
        if (ent->sampleCount + stts->r_FirstSampleInEntry > SampleNumber) {
            j = SampleNumber - stts->r_FirstSampleInEntry;
            *DTS = stts->r_CurrentDTS + j * (u64)ent->sampleDelta;
            if (duration) *duration = ent->sampleDelta;
            return GF_OK;
        }
        stts->r_CurrentDTS += (u64)ent->sampleCount * ent->sampleDelta;
        stts->r_FirstSampleInEntry += ent->sampleCount;
    }

    return GF_OK;
}

GF_Err stbl_GetSampleRAP(GF_SyncSampleBox *stss, u32 SampleNumber, GF_ISOSAPType *IsRAP, u32 *prevRAP, u32 *nextRAP)
{
    u32 i;
    
    if (!stss || !SampleNumber || !IsRAP) return GF_BAD_PARAM;
    
    if (prevRAP) *prevRAP = 0;
    if (nextRAP) *nextRAP = 0;

    *IsRAP = RAP_NO;

    for (i=0; i<stss->nb_entries; i++) {
        if (stss->sampleNumbers[i] == SampleNumber) {
            *IsRAP = RAP;
            return GF_OK;
        }
        else if (stss->sampleNumbers[i] > SampleNumber) {
            if (nextRAP) *nextRAP = stss->sampleNumbers[i];
            return GF_OK;
        }
        if (prevRAP) *prevRAP = stss->sampleNumbers[i];
    }
    return GF_OK;
}

GF_Err stbl_GetSampleInfos(GF_SampleTableBox *stbl, u32 sampleNumber, u64 *offset, u32 *chunkNumber, u32 *descIndex, GF_StscEntry **out_ent)
{
    GF_Err e;
    u32 i, offsetInChunk, size;
    GF_StscEntry *ent;

    if (!stbl || !sampleNumber || !offset || !chunkNumber || !descIndex) 
        return GF_BAD_PARAM;

    *offset = 0;
    *chunkNumber = *descIndex = 0;
    if (out_ent) *out_ent = NULL;

    if (!stbl->ChunkOffset || !stbl->SampleToChunk || !stbl->SampleSize) 
        return GF_ISOM_INVALID_FILE;

    ent = NULL;
    for (i=0; i<stbl->SampleToChunk->nb_entries; i++) {
        ent = &stbl->SampleToChunk->entries[i];
        if (sampleNumber < ent->firstChunk + ent->samplesPerChunk) {
            break;
        }
    }
    if (!ent) return GF_ISOM_INVALID_FILE;

    *descIndex = ent->sampleDescriptionIndex;
    *chunkNumber = ent->firstChunk + (sampleNumber - 1) / ent->samplesPerChunk;
    if (out_ent) *out_ent = ent;

    offsetInChunk = 0;
    for (i = ent->firstChunk; i < sampleNumber; i++) {
        e = stbl_GetSampleSize(stbl->SampleSize, i, &size);
        if (e) return e;
        offsetInChunk += size;
    }

    if (stbl->ChunkOffset->type == GF_ISOM_BOX_TYPE_STCO) {
        GF_ChunkOffsetBox *stco = (GF_ChunkOffsetBox *)stbl->ChunkOffset;
        if (*chunkNumber > stco->nb_entries) return GF_ISOM_INVALID_FILE;
        *offset = stco->offsets[*chunkNumber - 1] + offsetInChunk;
    } else {
        GF_ChunkLargeOffsetBox *co64 = (GF_ChunkLargeOffsetBox *)stbl->ChunkOffset;
        if (*chunkNumber > co64->nb_entries) return GF_ISOM_INVALID_FILE;
        *offset = co64->offsets[*chunkNumber - 1] + offsetInChunk;
    }

    return GF_OK;
}

#endif /*GPAC_DISABLE_ISOM*/

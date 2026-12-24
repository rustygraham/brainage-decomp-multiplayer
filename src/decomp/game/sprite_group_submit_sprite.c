#include "render_view.h"
#include "portable_types.h"
void SpriteGroup_SubmitSprite(void *object)
{
    RenderGroup *group = object;
    RenderParameters *p = &group->render;
    RenderEntry entries[128];
    RenderMatrix matrix;
    void *cell;
    RenderInt scale_x;
    RenderInt scale_y;
    RenderInt inverse_x;
    RenderInt inverse_y;
    RenderInt count;
    RenderInt i;
    scale_x = p->scale_x;
    cell = (void *)(uptr)p->instance->unknown[11];
    scale_y = p->scale_y;
    (void)FX_Inv(scale_x);
    (void)FX_Inv(p->scale_y);
    if (group->mirror != 0 && p->angle == 0) {
        scale_x *= -1;
        scale_y *= -1;
    }
    inverse_x = FX_Inv(scale_x);
    inverse_y = FX_Inv(scale_y);
    if (*(PanelHalf *)cell >= 128)
        return;
    if (p->scale_x != 0x1000 || p->scale_y != 0x1000 || p->angle != 0 || p->force_transform != 0) {
        RenderInt sine = FX_SinCosTable_[(p->angle >> 4) * 2];
        RenderInt cosine = FX_SinCosTable_[(p->angle >> 4) * 2 + 1];
        RenderInt matrix_index;
        matrix.m00 = RENDER_MUL(inverse_x, cosine);
        matrix.m01 = RENDER_MUL(inverse_x, sine);
        matrix.m10 = -RENDER_MUL(inverse_y, sine);
        matrix.m11 = RENDER_MUL(inverse_y, cosine);
        if (p->matrix_index != 0xffff) {
            NNS_G2dSetOamManagerAffine((void *)p->owner != object, &matrix, p->matrix_index);
            matrix_index = p->matrix_index;
        } else {
            matrix_index = NNS_G2dEntryOamManagerAffine(p->owner, &matrix);
        }
        matrix.m00 = RENDER_MUL(scale_x, cosine);
        matrix.m01 = RENDER_MUL(scale_x, sine);
        matrix.m10 = -RENDER_MUL(scale_y, sine);
        matrix.m11 = RENDER_MUL(scale_y, cosine);
        count = NNS_G2dMakeCellToOams(entries, 128, cell, &matrix, &p->position, matrix_index, p->option_24);
    } else {
        count = NNS_G2dMakeCellToOams(entries, 128, cell, 0, &p->position, 0, 0);
    }
    if (p->index_add != 0) {
        for (i = 0; i < count; ++i)
            entries[i].b.bits.index += (PanelWord)p->index_add;
    }
    if (p->field12_add != 0) {
        for (i = 0; i < count; ++i)
            entries[i].b.bits.palette += (PanelWord)p->field12_add;
    }
    if (p->field12_override != -1) {
        for (i = 0; i < count; ++i)
            entries[i].b.bits.palette = (PanelWord)p->field12_override;
    }
    if (p->field10_add != 0) {
        for (i = 0; i < count; ++i)
            entries[i].b.bits.priority += (PanelWord)p->field10_add;
    }
    if (group->mirror != 0) {
        RenderDimensions dimensions = data_020c7490;
        RenderInt position_x = p->position.x;
        RenderInt position_y = p->position.y;
        int simple = p->scale_x == 0x1000 && p->scale_y == 0x1000 && p->angle == 0 && p->force_transform == 0;
        RenderEntry *current;
        PanelWord reflected_origin;
        PanelWord negative_twice_y;
        i = 0;
        if (count > 0) {
        current = entries;
        reflected_origin = 0x100000u - (PanelWord)position_x;
        negative_twice_y = 0u - ((PanelWord)position_y << 1);
        do {
            RenderInt result_y;
            if (simple) {
                PanelByte y_byte;
                RenderInt height;
                current->a.flip.flip_x ^= 1u;
                current->a.flip.flip_y ^= 1u;
                current->a.bits.x = (reflected_origin + ((PanelWord)position_x - ((PanelWord)current->a.bits.x << 12))
                    - (PanelWord)dimensions.value[current->a.bits.shape][current->a.bits.size].x) >> 12;
                height = dimensions.value[current->a.bits.shape][current->a.bits.size].y;
                y_byte = entries[i].a.bytes[0];
                result_y = (RenderInt)(0xc0000u - ((PanelWord)height + ((PanelWord)y_byte << 12)));
                entries[i].a.bytes[0] = (PanelByte)(result_y / 0x1000);
            } else {
                current->a.bits.x = (reflected_origin + (((PanelWord)current->a.bits.x << 12) - (PanelWord)position_x)) >> 12;
                result_y = (RenderInt)(negative_twice_y + ((PanelWord)entries[i].a.bytes[0] << 12) + 0xc0000u);
                entries[i].a.bytes[0] = (PanelByte)(result_y / 0x1000);
            }
            ++i;
            ++current;
        } while (i < count);
        }
    }
    if (count == 0)
        return;
    NNS_G2dEntryOamManagerOam(p->owner, entries, count);
}

/*
 * dancer_draw.c -- Actor_PoseAndDraw (Main Executable 8002BEB4, with its nested function 8002BDE0): one dancer's frame.
 *
 * RETAIL RECONSTRUCTION (vanilla USA SLUS_011.59), read in Ghidra and proven equal to the untouched retail bytes by
 * tools/main_exe_diff.py (unit in tools/main_exe_units/actor_package.py, randomized states). The byte-match score is in
 * decomp/main_executable/byte_match.csv.
 *
 * Called at the end of every clip step (clip_step.c). In order:
 *  1. The camera is combined with the dancer's own matrix, so that everything after it works in the dancer's space.
 *  2. The pose: joint matrices from the clip, then each node's matrix from its parent's. Some characters have parts
 *     that move by themselves (Kelly's hair, Shorty's pigtails), so their overlay does this step.
 *  3. Is the dancer on the screen? Its position is projected; the margin is 0x24000 / depth, so it is wider for a
 *     dancer close to the camera. Worked example: depth 0x480 gives 128 pixels on each side.
 *  4. The model is drawn, then a reflection or a shadow, by the kind of stage.
 * While the game is paused the pose stays as it is and only the camera may move, so step 2 is replaced by a walk that
 * works out the light and screen matrices again.
 */
#include "dancer.h"

typedef struct { s16 vx, vy; } DVECTOR;
typedef void (*ActorFn)(Actor *actor);

typedef struct {
    u8 kind;                           /* +0x00 */
    u8 unk_01[0x33];
    MATRIX view;                       /* +0x34 */
} StageObject;

#define CHARACTERS 19
extern ActorFn CharOverlay_HandlerA[2][CHARACTERS];   /* 80052CE0 [side][id] before the pose */
extern ActorFn CharOverlay_HandlerB[2][CHARACTERS];   /* 80052D78 [side][id] after the drawing */
extern MATRIX g_CameraView;            /* 8005E4D0 */
extern s32 g_floor_hidden;             /* 8005E53C the camera's height, g_CamPos[1]; > 0: above the floor, so it shows */
extern u8 g_PauseFlag;                 /* 8005E7C4 */
extern MATRIX *g_LightSource;          /* 80060CB8 the light directions for the model being drawn */
extern MATRIX g_StageLightMatrix;      /* 80060DF8 the light directions turned with the stage */
extern Actor *g_PoseActor_Kelly;       /* 80060E1C Kelly's overlay reads the dancer from here */
extern Actor *g_PoseActor_KittyN;      /* 80060E24 */
extern StageObject *g_StageObject;     /* 8008A2C8 */
extern u8 g_Stage9Reflect;             /* 801E4A4C stage 9's overlay: reflections on */
extern u8 g_Stage6Reflect;             /* 801E53C7 stage 6's overlay: reflections on */

#define SPAD_MATRIX ((MATRIX *)0x1F800000)            /* two matrices in the processor's fast memory */

void Copy32Bytes(void *dst, const void *src);                                           /* 8001F0C8 */
MATRIX *CompMatrix(MATRIX *m0, MATRIX *m1, MATRIX *m2);                                 /* 8004572C PsyQ (GTE) */
MATRIX *TransposeMatrix(MATRIX *m, MATRIX *out);                                        /* 800462FC PsyQ */
MATRIX *MulMatrix0(MATRIX *m0, MATRIX *m1, MATRIX *out);                                /* 8004561C PsyQ (GTE) */
void VectorNormalSS(s16 *v, s16 *out);                                                  /* 8004543C PsyQ (GTE) */
void SetRotMatrix(MATRIX *m);                                                           /* 80045F4C PsyQ (GTE) */
void SetTransMatrix(MATRIX *m);                                                         /* 80045FDC PsyQ (GTE) */
void SetColorMatrix(MATRIX *m);                                                         /* 80045FAC PsyQ (GTE) */
void SetBackColor(int r, int g, int b);                                                 /* 8004603C PsyQ (GTE) */
s32 RotTransPers(SVECTOR *v, DVECTOR *screen, s32 *p, s32 *flag);                       /* 800460AC PsyQ (GTE) */
void Actor_SamplePoseOnScratchpad(Actor *actor);                                        /* 8002BADC */
void Pose_CopyValidMatrices(MATRIX *src, MATRIX *dst);                                  /* 800135AC */
void Actor_DrawShadow(Actor *actor, VECTOR *scale, MATRIX *m);                          /* 8002BBB8 */
void Actor_UpdateEffect(Actor *actor);                                                  /* 80019BA4 */
void Model_DrawTreeEntry(Node *root);                                                   /* 80029D4C */
void Model_DrawReflection(Node *node, Node *nodes, u8 *node_map, MATRIX *m);            /* 8002A46C */
void ModelTree_ScaleY(Node *nodes, int scale);                                          /* 8002BB14 */
void ModelTree_FinishWorld(Node *nodes, MATRIX *root, VECTOR *scale);                   /* 80012E7C */
/* these two and the overlays' own take: nodes, root, scale, root joint, cross-fade weight, position */
void Pose_RootTree(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);          /* 80012AE0 */
void ModelTree_ComposeRoot(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);  /* 80012F84 */

/* character overlays, called by address: player 1's copy and player 2's copy */
void Kelly_Pose_P1(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);   /* 801CFFFC */
void Kelly_Pose_P2(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);   /* 801D7650 */
void KittyN_Pose_P1(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);  /* 801CD734 */
void KittyN_Pose_P2(Node *n, MATRIX *root, VECTOR *s, MATRIX *m, int weight, VECTOR *pos);  /* 801D4550 */
void Shorty_Pigtails_P1(Actor *actor);                                                      /* 801CFE7C */
void Shorty_Pigtails_P2(Actor *actor);                                                      /* 801D74D0 */
void Columbo_PrePose_P1(Actor *actor);                                                      /* 801D0920 */
void Columbo_PrePose_P2(Actor *actor);                                                      /* 801D7F74 */
void Comet_Draw_P1(Node *nodes);                                                            /* 801D006C */
void Comet_Draw2_P1(Node *nodes);                                                           /* 801D0218 */
void Comet_Draw_P2(Node *nodes);                                                            /* 801D76C0 */
void Comet_Draw2_P2(Node *nodes);                                                           /* 801D786C */
void Tsutomu_Draw_P1(Node *nodes);                                                          /* 801CFB64 */
void Tsutomu_Draw_P2(Node *nodes);                                                          /* 801D6DB0 */
void ChichiSally_Draw_P1(Node *nodes);                                                      /* 801CF8B4 */
void ChichiSally_Draw_P2(Node *nodes);                                                      /* 801D6F08 */
void ChichiSally_Draw_P1c(Node *nodes);                                                     /* 801CFA20 the companion */
void ChichiSally_Draw_P2c(Node *nodes);                                                     /* 801D7074 */
void ChichiSally_Frame_P1c(Actor *actor);                                                   /* 801CF71C */
void ChichiSally_Frame_P2c(Actor *actor);                                                   /* 801D6D70 */

/* ------------------------------------------------------------------------ */
/* 8002BEB4  Actor_PoseAndDraw                           Confirmed           */
void Actor_PoseAndDraw(Actor *actor)
{
    MATRIX camera;                     /* sp+0x18 the camera as it was */
    MATRIX view;                       /* sp+0x38 camera x dancer */
    VECTOR scale;                      /* sp+0x58 */
    DVECTOR screen;                    /* sp+0x68 */
    SVECTOR place;                     /* sp+0x70 */
    s32 p, flag, depth, margin;
    u16 weight;
    int floor;

    /* For every node of the tree: light = light directions x the node's rotation with its scale taken out, and
     * screen = camera x world. */
    void Model_RefreshMatrices(Node *node)   /* 8002BDE0 */
    {
        MATRIX turn, rows;

        if (node != 0) {
            TransposeMatrix(&node->world, &rows);
            VectorNormalSS(rows.m[0], rows.m[0]);
            VectorNormalSS(rows.m[1], rows.m[1]);
            VectorNormalSS(rows.m[2], rows.m[2]);
            TransposeMatrix(&rows, &turn);
            MulMatrix0(g_LightSource, &turn, &node->light);
            CompMatrix(&g_CameraView, &node->world, &node->screen);
            Model_RefreshMatrices(node->sibling);
            Model_RefreshMatrices(node->child);
        }
    }

    Copy32Bytes(&camera, &g_CameraView);
    CompMatrix(&g_CameraView, &actor->draw, &view);
    scale.vx = (actor->scale_a.vx * actor->scale_b.vx >> 12) * actor->scale_c.vx >> 12;
    scale.vy = (actor->scale_a.vy * actor->scale_b.vy >> 12) * actor->scale_c.vy >> 12;
    scale.vz = (actor->scale_a.vz * actor->scale_b.vz >> 12) * actor->scale_c.vz >> 12;
    if (actor->posed == 0) {           /* the first pose has nothing to fade from */
        weight = actor->blend;
        actor->blend = 0x1000;
    }
    Copy32Bytes(&g_CameraView, &view);

    g_LightSource = &actor->light;
    if (g_StageObject->kind == 0 || g_StageObject->kind == 5) {
        /* 8002BFF0: these stages turn, and the light turns with them */
        MATRIX *turned = SPAD_MATRIX;

        Copy32Bytes(SPAD_MATRIX, &g_StageObject->view);
        turned->m[0][2] = -turned->m[0][2];
        turned->m[2][0] = -turned->m[2][0];
        TransposeMatrix(SPAD_MATRIX, SPAD_MATRIX + 1);
        MulMatrix0(g_LightSource, SPAD_MATRIX + 1, &g_StageLightMatrix);
        g_LightSource = &g_StageLightMatrix;
    }

    if (g_PauseFlag == 0) {
        /* 8002C05C: the pose */
        Actor_SamplePoseOnScratchpad(actor);
        if (actor->side < 2) {
            /* through a pointer: loads the table before the side */
            struct { ActorFn a[2][CHARACTERS]; } *handlers = (void *)CharOverlay_HandlerA;

            handlers->a[actor->side][actor->kind](actor);
        } else if (actor->kind == 12) {
            if (actor->side == 2)
                Columbo_PrePose_P1(actor);
            else
                Columbo_PrePose_P2(actor);
        }
        switch (actor->kind) {
        case 4:
            g_PoseActor_Kelly = actor;
            if (actor->side == 0)
                Kelly_Pose_P1(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
            else
                Kelly_Pose_P2(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
            goto finish;
        case 5:
            Pose_RootTree(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
            if (actor->side == 0)
                Shorty_Pigtails_P1(actor);
            else
                Shorty_Pigtails_P2(actor);
            goto finish;
        case 7:
            g_PoseActor_KittyN = actor;
            if (actor->side == 0)
                KittyN_Pose_P1(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
            else
                KittyN_Pose_P2(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
        finish:
            if (actor->squash < 0x1000)
                ModelTree_ScaleY(actor->nodes, actor->squash);
            ModelTree_FinishWorld(actor->nodes, &actor->root, &scale);
            break;
        default:
            if (actor->squash == 0x1000) {
                ModelTree_ComposeRoot(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
            } else {
                Pose_RootTree(actor->nodes, &actor->root, &scale, &actor->root_matrix, actor->blend, &actor->pos);
                ModelTree_ScaleY(actor->nodes, actor->squash);
                ModelTree_FinishWorld(actor->nodes, &actor->root, &scale);
            }
            break;
        }
    } else {
        Model_RefreshMatrices(actor->nodes);
    }
    Copy32Bytes(&g_CameraView, &camera);

    /* 8002C368: on the screen? */
    actor->visible = 0;
    SetRotMatrix(&view);
    SetTransMatrix(&view);
    place.vx = actor->pos.vx;
    place.vy = actor->pos.vy;
    place.vz = actor->pos.vz;
    depth = RotTransPers(&place, &screen, &p, &flag);
    if (depth >= 0x60 && depth < 0x1060 && flag >= 0) {
        margin = 0x24000 / depth;
        if (screen.vx > -margin && screen.vx < margin + 512 && screen.vy > -margin && screen.vy < margin + 240 &&
            actor->active && actor->shown_a && actor->shown_b) {
            SetColorMatrix(&actor->color);
            SetBackColor(actor->back_rgb[0], actor->back_rgb[1], actor->back_rgb[2]);
            actor->visible = 1;
            switch (actor->kind) {
            case 2:
                if (actor->side == 0) {
                    if (actor->costume == 0)
                        Comet_Draw_P1(actor->nodes);
                    else
                        Comet_Draw2_P1(actor->nodes);
                } else {
                    if (actor->costume == 0)
                        Comet_Draw_P2(actor->nodes);
                    else
                        Comet_Draw2_P2(actor->nodes);
                }
                break;
            case 14:
                switch (actor->side) {
                case 0: ChichiSally_Draw_P1(actor->nodes); break;
                case 1: ChichiSally_Draw_P2(actor->nodes); break;
                case 2: ChichiSally_Draw_P1c(actor->nodes); break;
                case 3: ChichiSally_Draw_P2c(actor->nodes); break;
                }
                break;
            case 3:
                if (actor->side == 0)
                    Tsutomu_Draw_P1(actor->nodes);
                else
                    Tsutomu_Draw_P2(actor->nodes);
                break;
            default:
                Model_DrawTreeEntry(actor->nodes);
                break;
            }
            if (g_floor_hidden > 0) {
                /* 8002C61C: 1 = reflection, 0 = shadow, -1 = neither */
                floor = 0;
                switch (g_StageObject->kind) {
                case 9:
                    if (g_Stage9Reflect)
                        floor = 1;
                    break;
                case 6:
                    if (g_Stage6Reflect)
                        floor = 1;
                    break;
                case 2:
                case 4:
                case 7:
                    floor = 1;
                    break;
                case 12:               /* player 1's Columbo has no shadow here */
                    if (actor->kind == 12 && actor->side == 2)
                        floor = -1;
                    break;
                case 11:
                    floor = -1;
                    break;
                }
                if (floor == 1) {
                    g_LightSource = &actor->light;
                    Model_DrawReflection(actor->nodes->next->next, actor->nodes, actor->node_map, &actor->draw);
                } else if (floor == 0) {
                    Actor_DrawShadow(actor, &scale, &view);
                }
            }
        }
    }

    /* 8002C6E4: keep the pose for a later cross-fade */
    if (g_PauseFlag == 0)
        Pose_CopyValidMatrices(actor->pose, actor->kept);
    if (actor->posed == 0) {
        actor->blend = weight;
        actor->posed = 1;
    }
    if (g_PauseFlag == 0) {
        if (actor->side < 2) {
            CharOverlay_HandlerB[actor->side][actor->kind](actor);
        } else if (actor->kind == 14) {
            if (actor->side == 2)
                ChichiSally_Frame_P1c(actor);
            else
                ChichiSally_Frame_P2c(actor);
        }
        if (g_PauseFlag == 0)
            Actor_UpdateEffect(actor);
    }
}

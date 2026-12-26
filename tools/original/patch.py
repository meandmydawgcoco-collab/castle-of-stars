"""patch.py <source copy>: the few places where the original's code lets the core listen in (core.c)"""
import sys, re
from pathlib import Path
R = Path(sys.argv[1]); 
def edit(f, *subs):
    p = R / f; s = p.read_text(encoding='utf8', errors='surrogateescape')
    if '/*core*/' in s: return
    for a, b in subs:
        assert s.count(a) >= 1, (f, a); s = s.replace(a, b, 1)
    p.write_text('/*core*/\n' + s, encoding='utf8', errors='surrogateescape', newline='\n')
edit('src/game/rendering_graph_node.c',
     ('static void geo_append_display_list(void *displayList, s16 layer) {', 'extern void core_piece(void *, void *, Mat4, Mat4 *, s16); extern s32 core_all;\nstatic void geo_append_display_list(void *displayList, s16 layer) {\n    if (gCurGraphNodeObject != NULL && gCurGraphNodeCamera != NULL && gCurGraphNodeCamera->matrixPtr != NULL) core_piece(gCurGraphNodeObject, displayList, gMatStack[gMatStackIndex], gCurGraphNodeCamera->matrixPtr, layer);\n'),
     ('static void geo_process_perspective(struct GraphNodePerspective *node) {\n    if (node->fnNode.func != NULL) {\n        node->fnNode.func(GEO_CONTEXT_RENDER, &node->fnNode.node, gMatStack[gMatStackIndex]);\n    }', 'extern f32 core_fov; extern void core_view(void);\nstatic void geo_process_perspective(struct GraphNodePerspective *node) {\n    if (node->fnNode.func != NULL) {\n        node->fnNode.func(GEO_CONTEXT_RENDER, &node->fnNode.node, gMatStack[gMatStackIndex]);\n    }\n    if (core_fov > 0) node->fov = core_fov;'),
     ('void geo_process_root(struct GraphNodeRoot *node, Vp *b, Vp *c, s32 clearColor) {', 'void geo_process_root(struct GraphNodeRoot *node, Vp *b, Vp *c, s32 clearColor) {\n    { extern void core_view(void); core_view(); }'),
     ('        if (shadowList != NULL) {\n            mtx = alloc', '        if (shadowList != NULL) {\n            { extern void core_shadow(void *, f32 *, s16, s8); if (gCurGraphNodeObject != NULL) core_shadow(gCurGraphNodeObject, shadowPos, shadowScale, node->shadowType); }\n            mtx = alloc'),
     ('    geo = node->sharedChild;\n', '    if (core_all) return TRUE;\n    geo = node->sharedChild;\n'))
edit('src/game/mario.c', ('    s32 inLoop = TRUE;\n    /**', '    s32 inLoop = TRUE;\n    { extern s32 core_follow; extern s32 core_mario(struct MarioState *); if (core_follow) { s32 r = core_mario(gMarioState); if (r >= 0) return r; } }\n    /**'))
edit('src/engine/surface_load.c', ('void load_object_collision_model(void) {', 'extern void core_solid_now(struct Object *, void *);\nvoid load_object_collision_model(void) {\n    core_solid_now(gCurrentObject, gCurrentObject->collisionData);'))
edit('src/game/paintings.c', ('gPaintingMarioFloorType = surface->type;', 'gPaintingMarioFloorType = surface ? surface->type : 0;'))      # (nothing under him: the old machine read a zero there, a PC falls over)
edit('src/game/level_update.c', ('area_get_warp_node(sWarpDest.nodeId);\n    u32 marioSpawnType', 'area_get_warp_node(sWarpDest.nodeId); if (!spawnNode || !spawnNode->object) for (spawnNode = gCurrentArea->warpNodes; spawnNode->next && !spawnNode->object;) spawnNode = spawnNode->next;      /* (no such way in: any other) */\n    u32 marioSpawnType'))
# (a level's models go with it: the original leaves their addresses behind, and Vanish Cap under the Moat asks for one it never loads)
edit('src/engine/level_script.c',
     ('static void level_cmd_init_level(void) {', 'static struct GraphNode *models_were[4][256]; static int models_deep;\nstatic void level_cmd_init_level(void) {\n    if (models_deep < 4) memcpy(models_were[models_deep], gLoadedGraphNodes, sizeof models_were[0]);\n    models_deep++;'),
     ('static void level_cmd_clear_level(void) {', 'static void level_cmd_clear_level(void) {\n    if (models_deep > 0 && --models_deep < 4) memcpy(gLoadedGraphNodes, models_were[models_deep], sizeof models_were[0]);'))
edit('src/audio/external.c', ('void play_sound(s32 soundBits, f32 *pos) {\n', 'extern s32 core_mute(u32, f32 *);\nvoid play_sound(s32 soundBits, f32 *pos) {\n    if (core_mute(soundBits, pos)) return;\n'))
# (a mole hit before it has found a hole: a crash in the original too, its own remark says so)
edit('src/game/behaviors/monty_mole.inc.c', ('    o->oMontyMoleCurrentHole->oMontyMoleHoleCooldown = 30;', '    if (o->oMontyMoleCurrentHole) o->oMontyMoleCurrentHole->oMontyMoleHoleCooldown = 30;'))
# (the amps come out before the camera: before the one that is looked through)
edit('src/game/behaviors/amp.inc.c', ('    f32 relativeTargetX = gLakituState.goalPos[0] - o->oPosX;\n    f32 relativeTargetZ = gLakituState.goalPos[2] - o->oPosZ;', '    extern f32 core_eye_at[3]; extern s32 core_eye_on;\n    f32 relativeTargetX = (core_eye_on ? core_eye_at[0] : gLakituState.goalPos[0]) - o->oPosX;\n    f32 relativeTargetZ = (core_eye_on ? core_eye_at[2] : gLakituState.goalPos[2]) - o->oPosZ;'))

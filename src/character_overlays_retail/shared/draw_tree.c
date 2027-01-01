/*
 * shared/draw_tree.c -- a character's model, drawn node by node. Comet has it, and so have Chichi and Sally. Retail has the
 * same routine twice. Only the nodes that the second one draws nearer to the viewer differ: TREE_B_NEARER(number), from the
 * character's header.
 */

/* What Mesh_Draw works in, and the walk's own variables. A walk is a function inside the function (GNU C): it uses them
 * as they are, through a pointer that the compiler passes in v0. */
#define DRAW_WORK \
    u32 seam_xy[0x1E00]; \
    u16 seam_z[0x1E00]; \
    u32 lit[10000]; \
    int number; \
    u8 *packets; \
    u32 *ot;

/* The whole model. The fifth node the walk comes to is drawn 16 steps nearer than it is. */
void OWN(DrawTreeA)(Node *root)
{
    DRAW_WORK

    void OWN(TreeWalkA)(Node *n)
    {
        void *mesh;

        if (n == 0)
            return;
        number++;
        packets = n->packets[g_DisplayBuffer];
        if (n->type == 1) {
            mesh = n->mesh;
            SetLightMatrix(&n->light);
            SetRotMatrix(&n->screen);
            SetTransMatrix(&n->screen);
            ot = g_OrderingTable;
            if (number == 4)
                g_OrderingTable -= 16;
            packets = Mesh_Draw(mesh, packets, &n->world, seam_xy, seam_z, lit);
            g_OrderingTable = ot;
        }
        OWN(TreeWalkA)(n->sibling);
        OWN(TreeWalkA)(n->child);
    }

    number = -1;
    OWN(TreeWalkA)(root);
}

/* The same again, with the character's own choice of nearer nodes. */
void OWN(DrawTreeB)(Node *root)
{
    DRAW_WORK

    void OWN(TreeWalkB)(Node *n)
    {
        void *mesh;

        if (n == 0)
            return;
        number++;
        packets = n->packets[g_DisplayBuffer];
        if (n->type == 1) {
            mesh = n->mesh;
            SetLightMatrix(&n->light);
            SetRotMatrix(&n->screen);
            SetTransMatrix(&n->screen);
            ot = g_OrderingTable;
            TREE_B_NEARER(number);
            packets = Mesh_Draw(mesh, packets, &n->world, seam_xy, seam_z, lit);
            g_OrderingTable = ot;
        }
        OWN(TreeWalkB)(n->sibling);
        OWN(TreeWalkB)(n->child);
    }

    number = -1;
    OWN(TreeWalkB)(root);
}

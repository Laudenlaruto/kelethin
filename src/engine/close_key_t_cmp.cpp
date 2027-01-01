// The close keys (srs/close_key_t_cmp).

int close_get_vnode_offset(int which)
{
    return which == 0 ? 0 : -1;
}

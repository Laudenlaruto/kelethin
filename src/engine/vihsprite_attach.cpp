// Attachment members of srs/VIHSprite. The classes are partial: only the members these
// functions touch.
#include "vihsprite.h"
#include "viscene.h"

int VIHSprite::AttachSkin(int sprite, VIScene &scene)
{
    if (scene.ShareSprite(sprite) < 0)
        return -1;
    VIHSpriteAttachment attachment;
    attachment.sprite = sprite;
    attachment.node = -1;
    return attachments.Add(attachment);
}

int VIHSprite::Attach(int sprite, int node, VIScene &scene)
{
    if (scene.ShareSprite(sprite) < 0)
        return -1;
    VIHSpriteAttachment attachment;
    attachment.node = node;
    attachment.sprite = sprite;
    return attachments.Add(attachment);
}

int VIHSprite::Detach(int index, VIScene &scene)
{
    if (scene.ReleaseSprite(attachments[index].sprite) < 0)
        return -1;
    return attachments.Erase(index);
}

int VIHSprite::GetNextAttach(int index) const
{
    if (attachments.Next(index) == attachments.End())
        return -1;
    return attachments.Next(index);
}

int VIHSprite::GetPrevAttach(int index) const
{
    if (index == attachments.Begin())
        return -1;
    return attachments.Prev(index);
}

int VIHSprite::GetLastAttach() const
{
    if (!attachments.Size())
        return -1;
    return attachments.Prev(attachments.End());
}

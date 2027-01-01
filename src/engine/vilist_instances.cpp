#include "../ptrint.h"
#include "vielements.h"
#include "vicontainers.h"

typedef void (*VIXMLCallback)(VIXMLCallbackData);
typedef VIScene::VISceneOccup VISceneOccup;

template ptrint VIList<char *>::Begin() const;
template VIList<VIXMLCallback>::~VIList();
template ptrint VIList<VIXMLCallback>::Begin() const;
template VIList<VISceneOccup>::VIList();
template VIList<VISceneOccup>::~VIList();
template int VIList<VISceneOccup>::Init();
template int VIList<VISceneOccup>::Clear();
template int VIList<VISceneOccup>::Size() const;
template ptrint VIList<VISceneOccup>::Add();
template ptrint VIList<VISceneOccup>::Erase(ptrint);
template ptrint VIList<VISceneOccup>::End() const;
template int VIList<VIMaterial>::Init();
template int VIList<VIMaterial>::Clear();
template ptrint VIList<VIMaterial>::Add();
template ptrint VIList<VIMaterial>::Erase(ptrint);
template int VIList<VIActor>::Init();
template int VIList<VIActor>::Clear();
template ptrint VIList<VIActor>::Add();
template ptrint VIList<VIActor>::Erase(ptrint);
template ptrint VIList<VIActor>::Next(ptrint) const;

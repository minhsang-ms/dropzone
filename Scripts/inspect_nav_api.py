import unreal
unreal.log('Recast '+str(getattr(unreal,'RecastNavMesh',None)))
unreal.log('NavSystem '+str(getattr(unreal,'NavigationSystemV1',None)))
if hasattr(unreal,'NavigationSystemV1'):
    unreal.log(str([x for x in dir(unreal.NavigationSystemV1) if 'build' in x.lower() or 'nav' in x.lower()]))
if hasattr(unreal,'RecastNavMesh'):
    unreal.log(str([x for x in dir(unreal.RecastNavMesh) if 'generation' in x.lower() or 'tile' in x.lower()]))

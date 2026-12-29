import unreal
for n in ['NavMeshRuntimeGeneration','RecastNavMesh']:
 unreal.log(n+' '+str(getattr(unreal,n,None)))
if hasattr(unreal,'NavMeshRuntimeGeneration'): unreal.log(str(dir(unreal.NavMeshRuntimeGeneration)))

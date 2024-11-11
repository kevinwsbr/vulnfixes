GF_EXPORT
GF_Proto *gf_sg_proto_new(GF_SceneGraph *inScene, u32 ProtoID, const char *name, Bool unregistered)
{
    GF_Proto *tmp;
    if (!inScene) return NULL;

    /*make sure we don't define a proto already defined in this scope*/
    if (!unregistered) {
        tmp = gf_sg_find_proto(inScene, ProtoID, name);
        if (tmp) {
            GF_LOG(GF_LOG_ERROR, GF_LOG_SCENE, ("[Scenegraph] PROTO %s redefined - skipping loading\n", name));
            return NULL;
        }
    }

    GF_SAFEALLOC(tmp, GF_Proto)
    if (!tmp) return NULL;

    tmp->proto_fields = gf_list_new();
    tmp->node_code = gf_list_new();
    tmp->parent_graph = inScene;
    tmp->sub_graph = gf_sg_new_subscene(inScene);
    tmp->instances = gf_list_new();

    if (name)
        tmp->Name = gf_strdup(name);
    else
        tmp->Name = gf_strdup("Unnamed Proto");
    tmp->ID = ProtoID;
    if (!unregistered) {
        gf_list_add(inScene->protos, tmp);
    } else {
        gf_list_add(inScene->unregistered_protos, tmp);
    }
    return tmp;
}

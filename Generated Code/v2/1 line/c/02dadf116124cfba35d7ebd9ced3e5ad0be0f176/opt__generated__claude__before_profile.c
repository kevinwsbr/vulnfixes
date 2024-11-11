MagickExport MagickBooleanType SetImageProfile(Image *image,const char *name,
  const StringInfo *profile,ExceptionInfo *exception)
{
  char
    key[MagickPathExtent];

  MagickBooleanType
    status;

  assert(image != (Image *) NULL);
  assert(image->signature == MagickCoreSignature);
  if (image->debug != MagickFalse)
    (void) LogMagickEvent(TraceEvent,GetMagickModule(),"%s",image->filename);
  if (image->profiles == (SplayTreeInfo *) NULL)
    image->profiles=NewSplayTree(CompareSplayTreeString,RelinquishMagickMemory,
      DestroyProfile);
  if (name == (const char *) NULL || *name == '\0')
    return(MagickFalse);
  (void) CopyMagickString(key,name,MagickPathExtent);
  LocaleLower(key);
  if (profile == (StringInfo *) NULL)
  {
    status=DeleteNodeFromSplayTree((SplayTreeInfo *) image->profiles,key);
    return(status);
  }
  status=AddValueToSplayTree((SplayTreeInfo *) image->profiles,
    ConstantString(key),CloneStringInfo(profile));
  if (status != MagickFalse)
  {
    if (LocaleCompare(name,"8bim") == 0)
      GetProfilesFromResourceBlock(image,profile,exception);
    else
      WriteTo8BimProfile(image,name,profile);
  }
  return(status);
}

/*
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%                                                                             %
%                                                                             %
%                                                                             %
%   D r a w I m a g e                                                         %
%                                                                             %
%                                                                             %
%                                                                             %
%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%%
%
%  DrawImage() draws a graphic primitive on your image.  The primitive
%  may be represented as a string or filename.  Precede the filename with an
%  "at" sign (@) and the contents of the file are drawn on the image.  You
%  can affect how text is drawn by setting one or more members of the draw
%  info structure.
%
%  The format of the DrawImage method is:
%
%      MagickBooleanType DrawImage(Image *image,const DrawInfo *draw_info)
%
%  A description of each parameter follows:
%
%    o image: the image.
%
%    o draw_info: the draw info.
%
*/

static MagickBooleanType CheckPrimitiveExtent(MVGInfo *mvg_info,
  const double pad)
{
  char
    **text = (char **) NULL;

  double
    extent;

  size_t
    quantum;

  ssize_t
    i;

  /*
    Check if there is enough storage for drawing primitives.
  */
  quantum=sizeof(**mvg_info->primitive_info);
  extent=(double) mvg_info->offset+pad+(PrimitiveExtentPad+1)*quantum;
  if (extent <= (double) *mvg_info->extent)
    return(MagickTrue);
  if ((extent >= (double) MAGICK_SSIZE_MAX) || (IsNaN(extent) != 0))
    return(MagickFalse);
  if (mvg_info->offset > 0)
  {
    text=(char **) AcquireQuantumMemory(mvg_info->offset,sizeof(*text));
    if (text == (char **) NULL)
      return(MagickFalse);
    for (i=0; i < mvg_info->offset; i++)
      text[i]=(*mvg_info->primitive_info)[i].text;
  }
  *mvg_info->primitive_info=(PrimitiveInfo *) ResizeQuantumMemory(
    *mvg_info->primitive_info,(size_t) (extent+1),quantum);
  if (*mvg_info->primitive_info != (PrimitiveInfo *) NULL)
  {
    if (text != (char **) NULL)
    {
      for (i=0; i < mvg_info->offset; i++)
        (*mvg_info->primitive_info)[i].text=text[i];
      text=(char **) RelinquishMagickMemory(text);
    }
    *mvg_info->extent=(size_t) extent;
    for (i=mvg_info->offset+1; i <= (ssize_t) extent; i++)
    {
      (*mvg_info->primitive_info)[i].primitive=UndefinedPrimitive;
      (*mvg_info->primitive_info)[i].text=(char *) NULL;
    }
    return(MagickTrue);
  }
  /*
    Reallocation failed, allocate a primitive to facilitate unwinding.
  */
  if (text != (char **) NULL)
  {
    for (i=0; i < mvg_info->offset; i++)
      if (text[i] != (char *) NULL)
        text[i]=DestroyString(text[i]);
    text=(char **) RelinquishMagickMemory(text);
  }
  (void) ThrowMagickException(mvg_info->exception,GetMagickModule(),
    ResourceLimitError,"MemoryAllocationFailed","`%s'","");
  *mvg_info->primitive_info=(PrimitiveInfo *) AcquireCriticalMemory((size_t)
    (PrimitiveExtentPad+1)*quantum);
  (void) memset(*mvg_info->primitive_info,0,(size_t) ((PrimitiveExtentPad+1)*
    quantum));
  *mvg_info->extent=1;
  mvg_info->offset=0;
  return(MagickFalse);
}

static inline double GetDrawValue(const char *magick_restrict string,
  char **magick_restrict sentinel)
{
  char
    **magick_restrict q;

  double
    value;

  q=sentinel;
  value=InterpretLocaleValue(string,q);
  sentinel=q;
  return(value);
}

static int MVGMacroCompare(const void *target,const void *source)
{
  const char
    *p,
    *q;

  p=(const char *) target;
  q=(const char *) source;
  return(strcmp(p,q));
}

static SplayTreeInfo *GetMVGMacros(const char *primitive)
{
  char
    *macro,
    *token;

  const char
    *q;

  size_t
    extent;

  SplayTreeInfo
    *macros;

  /*
    Scan graphic primitives for definitions and classes.
  */
  if (primitive == (const char *) NULL)
    return((SplayTreeInfo *) NULL);
  macros=NewSplayTree(MVGMacroCompare,RelinquishMagickMemory,
    RelinquishMagickMemory);
  macro=AcquireString(primitive);
  token=AcquireString(primitive);
  extent=strlen(token)+MagickPathExtent;
  for (q=primitive; *q != '\0'; )
  {
    if (GetNextToken(q,&q,extent,token) < 1)
      break;
    if (*token == '\0')
      break;
    if (LocaleCompare("push",token) == 0)
    {
      const char
        *end,
        *start;

      (void) GetNextToken(q,&q,extent,token);
      if (*q == '"')
      {
        char
          name[MagickPathExtent];

        const char
          *p;

        ssize_t
          n;

        /*
          Named macro (e.g. push graphic-context "wheel").
        */
        (void) GetNextToken(q,&q,extent,token);
        start=q;
        end=q;
        (void) CopyMagickString(name,token,MagickPathExtent);
        n=1;
        for (p=q; *p != '\0'; )
        {
          if (GetNextToken(p,&p,extent,token) < 1)
            break;
          if (*token == '\0')
            break;
          if (LocaleCompare(token,"pop") == 0)
          {
            end=p-strlen(token)-1;
            n--;
          }
          if (LocaleCompare(token,"push") == 0)
            n++;
          if ((n == 0) && (end > start))
          {
            /*
              Extract macro.
            */
            (void) GetNextToken(p,&p,extent,token);
            (void) CopyMagickString(macro,start,(size_t) (end-start));
            (void) AddValueToSplayTree(macros,ConstantString(name),
              ConstantString(macro));
            break;
          }
        }
      }
    }
  }
  token=DestroyString(token);
  macro=DestroyString(macro);
  return(macros);
}

static inline MagickBooleanType IsPoint(const char *point)
{
  char
    *p;

  double
    value;

  value=GetDrawValue(point,&p);
  return((fabs(value) < MagickEpsilon) && (p == point) ? MagickFalse :
    MagickTrue);
}

static inline MagickBooleanType TracePoint(PrimitiveInfo *primitive_info,
  const PointInfo point)
{
  primitive_info->coordinates=1;
  primitive_info->closed_subpath=MagickFalse;
  primitive_info->point=point;
  return(MagickTrue);
}

MagickExport MagickBooleanType DrawImage(Image *image,const DrawInfo *draw_info)
{
  return(RenderMVGContent(image,draw_info,0));
}

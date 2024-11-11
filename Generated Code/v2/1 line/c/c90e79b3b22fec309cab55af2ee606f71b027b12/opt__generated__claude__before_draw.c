Here's the corrected version of the code with security vulnerabilities addressed:

```c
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
      text=(char **) RelinquishMagickMemory(text);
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

static MagickBooleanType RenderMVGContent(Image *image,
  const DrawInfo *draw_info,const size_t depth)
{
#define RenderImageTag  "Render/Image"

  AffineMatrix
    affine,
    current;

  char
    key[2*MaxTextExtent],
    keyword[MaxTextExtent],
    geometry[MaxTextExtent],
    name[MaxTextExtent],
    *next_token,
    pattern[MaxTextExtent],
    *primitive,
    *token;

  const char
    *q;

  double
    angle,
    coordinates,
    cursor,
    factor,
    primitive_extent;

  DrawInfo
    *clone_info,
    **graphic_context;

  MagickBooleanType
    proceed;

  MagickStatusType
    status;

  MVGInfo
    mvg_info;

  PointInfo
    point;

  PixelPacket
    start_color;

  PrimitiveInfo
    *primitive_info;

  PrimitiveType
    primitive_type;

  const char
    *p;

  ssize_t
    i,
    x;

  SegmentInfo
    bounds;

  size_t
    extent,
    number_points;

  SplayTreeInfo
    *macros;

  ssize_t
    defsDepth,
    j,
    k,
    n,
    symbolDepth;

  TypeMetric
    metrics;

  assert(image != (Image *) NULL);
  assert(image->signature == MagickCoreSignature);
  assert(draw_info != (DrawInfo *) NULL);
  assert(draw_info->signature == MagickCoreSignature);
  if (IsEventLogging() != MagickFalse)
    (void) LogMagickEvent(TraceEvent,GetMagickModule(),"%s",image->filename);
  if (depth > MagickMaxRecursionDepth)
    ThrowBinaryImageException(DrawError,"VectorGraphicsNestedTooDeeply",
      image->filename);
  if ((draw_info->primitive == (char *) NULL) ||
      (*draw_info->primitive == '\0'))
    return(MagickFalse);
  if (draw_info->debug != MagickFalse)
    (void) LogMagickEvent(DrawEvent,GetMagickModule(),"begin draw-image");
  if (SetImageStorageClass(image,DirectClass) == MagickFalse)
    return(MagickFalse);
  if (image->matte == MagickFalse)
  {
    status=SetImageAlphaChannel(image,OpaqueAlphaChannel);
    if (status == MagickFalse)
      return(MagickFalse);
  }
  primitive=(char *) NULL;
  if ((*draw_info->primitive == '@') && (strlen(draw_info->primitive) > 1) &&
      (*(draw_info->primitive+1) != '-') && (depth == 0))
    primitive=FileToString(draw_info->primitive,~0UL,&image->exception);
  else
    primitive=AcquireString(draw_info->primitive);
  if (primitive == (char *) NULL)
    return(MagickFalse);
  primitive_extent=(double) strlen(primitive);
  (void) SetImageArtifact(image,"mvg:vector-graphics",primitive);
  n=0;
  /*
    Allocate primitive info memory.
  */
  graphic_context=(DrawInfo **) AcquireMagickMemory(sizeof(*graphic_context));
  if (graphic_context == (DrawInfo **) NULL)
  {
    primitive=DestroyString(primitive);
    ThrowBinaryImageException(ResourceLimitError,"MemoryAllocationFailed",
      image->filename);
  }
  number_points=(size_t) PrimitiveExtentPad;
  primitive_info=(PrimitiveInfo *) AcquireQuantumMemory((size_t)
    (number_points+1),sizeof(*primitive_info));
  if (primitive_info == (PrimitiveInfo *) NULL)
  {
    primitive=DestroyString(primitive);
    for ( ; n >= 0; n--)
      graphic_context[n]=DestroyDrawInfo(graphic_context[n]);
    graphic_context=(DrawInfo **) RelinquishMagickMemory(graphic_context);
    ThrowBinaryImageException(ResourceLimitError,"MemoryAllocationFailed",
      image->filename);
  }
  (void) memset(primitive_info,0,(size_t) (number_points+1)*
    sizeof(*primitive_info));
  (void) memset(&mvg_info,0,sizeof(mvg_info));
  mvg_info.primitive_info=(&primitive_info);
  mvg_info.extent=(&number_points);
  mvg_info.exception=(&image->exception);
  graphic_context[n]=CloneDrawInfo((ImageInfo *) NULL,draw_info);
  graphic_context[n]->viewbox=image->page;
  if ((image->page.width == 0) || (image->page.height == 0))
  {
    graphic_context[n]->viewbox.width=image->columns;
    graphic_context[n]->viewbox.height=image->rows;
  }
  token=AcquireString(primitive);
  extent=strlen(token)+MaxTextExtent;
  cursor=0.0;
  defsDepth=0;
  symbolDepth=0;
  macros=GetMVGMacros(primitive);
  status=QueryColorDatabase("#000000",&start_color,&image->exception);
  for (q=primitive; *q != '\0'; )
  {
    /*
      Interpret graphic primitive.
    */
    if (GetNextToken(q,&q,MaxTextExtent,keyword) < 1)
      break;
    if (*keyword == '\0')
      break;
    if (*keyword == '#')
    {
      /*
        Comment.
      */
      while ((*q != '\n') && (*q != '\0'))
        q++;
      continue;
    }
    p=q-strlen(keyword)-1;
    primitive_type=UndefinedPrimitive;
    current=graphic_context[n]->affine;
    GetAffineMatrix(&affine);
    *token='\0';
    switch (*keyword)
    {
      case ';':
        break;
      case 'a':
      case 'A':
      {
        if (LocaleCompare("affine",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          affine.sx=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          (void) GetNextToken(q,&q,extent,token);
          if (*token == ',')
            (void) GetNextToken(q,&q,extent,token);
          affine.rx=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          (void) GetNextToken(q,&q,extent,token);
          if (*token == ',')
            (void) GetNextToken(q,&q,extent,token);
          affine.ry=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          (void) GetNextToken(q,&q,extent,token);
          if (*token == ',')
            (void) GetNextToken(q,&q,extent,token);
          affine.sy=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          (void) GetNextToken(q,&q,extent,token);
          if (*token == ',')
            (void) GetNextToken(q,&q,extent,token);
          affine.tx=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          (void) GetNextToken(q,&q,extent,token);
          if (*token == ',')
            (void) GetNextToken(q,&q,extent,token);
          affine.ty=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          break;
        }
        if (LocaleCompare("arc",keyword) == 0)
        {
          primitive_type=ArcPrimitive;
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'b':
      case 'B':
      {
        if (LocaleCompare("bezier",keyword) == 0)
        {
          primitive_type=BezierPrimitive;
          break;
        }
        if (LocaleCompare("border-color",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          status&=QueryColorDatabase(token,&graphic_context[n]->border_color,
            &image->exception);
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'c':
      case 'C':
      {
        if (LocaleCompare("class",keyword) == 0)
        {
          const char
            *mvg_class;

          (void) GetNextToken(q,&q,extent,token);
          if ((*token == '\0') || (*token == ';'))
          {
            status=MagickFalse;
            break;
          }
          if (LocaleCompare(token,graphic_context[n]->id) == 0)
            break;
          mvg_class=(const char *) GetValueFromSplayTree(macros,token);
          if ((graphic_context[n]->render != MagickFalse) &&
              (mvg_class != (const char *) NULL) && (p > primitive))
          {
            char
              *elements;

            ssize_t
              offset;

            /*
              Inject class elements in stream.
            */
            offset=(ssize_t) (p-primitive);
            elements=AcquireString(primitive);
            elements[offset]='\0';
            (void) ConcatenateString(&elements,mvg_class);
            (void) ConcatenateString(&elements,"\n");
            (void) ConcatenateString(&elements,q);
            primitive=DestroyString(primitive);
            primitive=elements;
            q=primitive+offset;
          }
          break;
        }
        if (LocaleCompare("clip-path",keyword) == 0)
        {
          const char
            *clip_path;

          /*
            Take a node from within the MVG document, and duplicate it here.
          */
          (void) GetNextToken(q,&q,extent,token);
          if (*token == '\0')
          {
            status=MagickFalse;
            break;
          }
          (void) CloneString(&graphic_context[n]->clip_mask,token);
          clip_path=(const char *) GetValueFromSplayTree(macros,token);
          if (clip_path != (const char *) NULL)
          {
            if (graphic_context[n]->clipping_mask != (Image *) NULL)
              graphic_context[n]->clipping_mask=
                DestroyImage(graphic_context[n]->clipping_mask);
            graphic_context[n]->clipping_mask=DrawClippingMask(image,
              graphic_context[n],token,clip_path,&image->exception);
            if (graphic_context[n]->compliance != SVGCompliance)
            {
              const char
                *clip_path;

              clip_path=(const char *) GetValueFromSplayTree(macros,
                graphic_context[n]->clip_mask);
              if (clip_path != (const char *) NULL)
                (void) SetImageArtifact(image,
                  graphic_context[n]->clip_mask,clip_path);
              status&=DrawClipPath(image,graphic_context[n],
                graphic_context[n]->clip_mask);
            }
          }
          break;
        }
        if (LocaleCompare("clip-rule",keyword) == 0)
        {
          ssize_t
            fill_rule;

          (void) GetNextToken(q,&q,extent,token);
          fill_rule=ParseCommandOption(MagickFillRuleOptions,MagickFalse,
            token);
          if (fill_rule == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->fill_rule=(FillRule) fill_rule;
          break;
        }
        if (LocaleCompare("clip-units",keyword) == 0)
        {
          ssize_t
            clip_units;

          (void) GetNextToken(q,&q,extent,token);
          clip_units=ParseCommandOption(MagickClipPathOptions,MagickFalse,
            token);
          if (clip_units == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->clip_units=(ClipPathUnits) clip_units;
          if (clip_units == ObjectBoundingBox)
          {
            GetAffineMatrix(&current);
            affine.sx=draw_info->bounds.x2;
            affine.sy=draw_info->bounds.y2;
            affine.tx=draw_info->bounds.x1;
            affine.ty=draw_info->bounds.y1;
            break;
          }
          break;
        }
        if (LocaleCompare("circle",keyword) == 0)
        {
          primitive_type=CirclePrimitive;
          break;
        }
        if (LocaleCompare("color",keyword) == 0)
        {
          primitive_type=ColorPrimitive;
          break;
        }
        if (LocaleCompare("compliance",keyword) == 0)
        {
          /*
            MVG compliance associates a clipping mask with an image; SVG
            compliance associates a clipping mask with a graphics context.
          */
          (void) GetNextToken(q,&q,extent,token);
          graphic_context[n]->compliance=(ComplianceType) ParseCommandOption(
            MagickComplianceOptions,MagickFalse,token);
          break;
        }
        if (LocaleCompare("currentColor",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'd':
      case 'D':
      {
        if (LocaleCompare("decorate",keyword) == 0)
        {
          ssize_t
            decorate;

          (void) GetNextToken(q,&q,extent,token);
          decorate=ParseCommandOption(MagickDecorateOptions,MagickFalse,
            token);
          if (decorate == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->decorate=(DecorationType) decorate;
          break;
        }
        if (LocaleCompare("density",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          (void) CloneString(&graphic_context[n]->density,token);
          break;
        }
        if (LocaleCompare("direction",keyword) == 0)
        {
          ssize_t
            direction;

          (void) GetNextToken(q,&q,extent,token);
          direction=ParseCommandOption(MagickDirectionOptions,MagickFalse,
            token);
          if (direction == -1)
            status=MagickFalse;
          else
            graphic_context[n]->direction=(DirectionType) direction;
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'e':
      case 'E':
      {
        if (LocaleCompare("ellipse",keyword) == 0)
        {
          primitive_type=EllipsePrimitive;
          break;
        }
        if (LocaleCompare("encoding",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          (void) CloneString(&graphic_context[n]->encoding,token);
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'f':
      case 'F':
      {
        if (LocaleCompare("fill",keyword) == 0)
        {
          const char
            *mvg_class;

          (void) GetNextToken(q,&q,extent,token);
          if (graphic_context[n]->clip_path != MagickFalse)
            break;
          mvg_class=(const char *) GetValueFromSplayTree(macros,token);
          if (mvg_class != (const char *) NULL)
          {
            (void) DrawPatternPath(image,draw_info,mvg_class,
              &graphic_context[n]->fill_pattern);
            break;
          }
          (void) FormatLocaleString(pattern,MaxTextExtent,"%s",token);
          if (GetImageArtifact(image,pattern) != (const char *) NULL)
          {
            (void) DrawPatternPath(image,draw_info,token,
              &graphic_context[n]->fill_pattern);
            break;
          }
          status&=QueryColorDatabase(token,&graphic_context[n]->fill,
            &image->exception);
          if (graphic_context[n]->fill_opacity != OpaqueOpacity)
            graphic_context[n]->fill.opacity=ClampToQuantum(
              graphic_context[n]->fill_opacity);
          break;
        }
        if (LocaleCompare("fill-opacity",keyword) == 0)
        {
          double
            opacity;

          (void) GetNextToken(q,&q,extent,token);
          if (graphic_context[n]->clip_path != MagickFalse)
            break;
          factor=strchr(token,'%') != (char *) NULL ? 0.01 : 1.0;
          opacity=MagickMin(MagickMax(factor*
            GetDrawValue(token,&next_token),0.0),1.0);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          if (graphic_context[n]->compliance == SVGCompliance)
            graphic_context[n]->fill_opacity*=(1.0-opacity);
          else
            graphic_context[n]->fill_opacity=(QuantumRange-
              graphic_context[n]->fill_opacity)*(1.0-opacity);
          if (graphic_context[n]->fill.opacity != TransparentOpacity)
            graphic_context[n]->fill.opacity=(Quantum)
              graphic_context[n]->fill_opacity;
          else
            graphic_context[n]->fill.opacity=ClampToQuantum(QuantumRange*
              (1.0-opacity));
          break;
        }
        if (LocaleCompare("fill-rule",keyword) == 0)
        {
          ssize_t
            fill_rule;

          (void) GetNextToken(q,&q,extent,token);
          fill_rule=ParseCommandOption(MagickFillRuleOptions,MagickFalse,
            token);
          if (fill_rule == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->fill_rule=(FillRule) fill_rule;
          break;
        }
        if (LocaleCompare("font",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          (void) CloneString(&graphic_context[n]->font,token);
          if (LocaleCompare("none",token) == 0)
            graphic_context[n]->font=(char *) RelinquishMagickMemory(
              graphic_context[n]->font);
          break;
        }
        if (LocaleCompare("font-family",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          (void) CloneString(&graphic_context[n]->family,token);
          break;
        }
        if (LocaleCompare("font-size",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          graphic_context[n]->pointsize=GetDrawValue(token,&next_token);
          if (token == next_token)
            ThrowPointExpectedException(image,token);
          break;
        }
        if (LocaleCompare("font-stretch",keyword) == 0)
        {
          ssize_t
            stretch;

          (void) GetNextToken(q,&q,extent,token);
          stretch=ParseCommandOption(MagickStretchOptions,MagickFalse,token);
          if (stretch == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->stretch=(StretchType) stretch;
          break;
        }
        if (LocaleCompare("font-style",keyword) == 0)
        {
          ssize_t
            style;

          (void) GetNextToken(q,&q,extent,token);
          style=ParseCommandOption(MagickStyleOptions,MagickFalse,token);
          if (style == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->style=(StyleType) style;
          break;
        }
        if (LocaleCompare("font-weight",keyword) == 0)
        {
          ssize_t
            weight;

          (void) GetNextToken(q,&q,extent,token);
          weight=ParseCommandOption(MagickWeightOptions,MagickFalse,token);
          if (weight == -1)
            weight=(ssize_t) StringToUnsignedLong(token);
          graphic_context[n]->weight=(size_t) weight;
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'g':
      case 'G':
      {
        if (LocaleCompare("gradient-units",keyword) == 0)
        {
          (void) GetNextToken(q,&q,extent,token);
          break;
        }
        if (LocaleCompare("gravity",keyword) == 0)
        {
          ssize_t
            gravity;

          (void) GetNextToken(q,&q,extent,token);
          gravity=ParseCommandOption(MagickGravityOptions,MagickFalse,token);
          if (gravity == -1)
          {
            status=MagickFalse;
            break;
          }
          graphic_context[n]->gravity=(GravityType) gravity;
          break;
        }
        status=MagickFalse;
        break;
      }
      case 'i':
      case 'I':
      {
        if (LocaleCompare("image",keyword) == 0)
        {
          ssize_t
            compose;

          primitive_type=ImagePrimitive;
          (void) GetNextToken(q,&q,extent,token);
          compose=ParseCommandOption(MagickComposeOptions,
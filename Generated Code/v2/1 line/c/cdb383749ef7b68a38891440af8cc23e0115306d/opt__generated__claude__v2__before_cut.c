#include "MagickCore/studio.h"
#include "MagickCore/attribute.h"
#include "MagickCore/blob.h"
#include "MagickCore/blob-private.h"
#include "MagickCore/cache.h"
#include "MagickCore/color.h"
#include "MagickCore/color-private.h"
#include "MagickCore/colormap.h"
#include "MagickCore/colormap-private.h"
#include "MagickCore/exception.h"
#include "MagickCore/exception-private.h"
#include "MagickCore/image.h"
#include "MagickCore/image-private.h"
#include "MagickCore/list.h"
#include "MagickCore/magick.h"
#include "MagickCore/memory_.h"
#include "MagickCore/pixel-accessor.h"
#include "MagickCore/quantum-private.h"
#include "MagickCore/static.h"
#include "MagickCore/string_.h"
#include "MagickCore/module.h"
#include "MagickCore/utility.h"
#include "MagickCore/utility-private.h"

typedef struct
{
  unsigned Width;
  unsigned Height;
  unsigned Reserved;
} CUTHeader;

typedef struct
{
  char FileId[2];
  unsigned Version;
  unsigned Size;
  char FileType;
  char SubType;
  unsigned BoardID;
  unsigned GraphicsMode;
  unsigned MaxIndex;
  unsigned MaxRed;
  unsigned MaxGreen;
  unsigned MaxBlue;
  char PaletteId[20];
} CUTPalHeader;

static MagickBooleanType InsertRow(Image *image,ssize_t bpp,unsigned char *p,
  ssize_t y,ExceptionInfo *exception)
{
  int
    bit;

  Quantum
    index;

  register Quantum
    *q;

  ssize_t
    x;

  if (y < 0 || y >= (ssize_t) image->rows)
    return(MagickFalse);

  q=QueueAuthenticPixels(image,0,y,image->columns,1,exception);
  if (q == (Quantum *) NULL)
    return(MagickFalse);

  switch (bpp)
    {
    case 1:
      for (x=0; x < (ssize_t) image->columns; x++)
        {
          if (x % 8 == 0)
            {
              if (x/8 >= (ssize_t) image->columns)
                break;
              bit = 0x80;
            }
          index=((*p) & bit ? 0x01 : 0x00);
          SetPixelIndex(image,index,q);
          if (index < image->colors)
            SetPixelViaPixelInfo(image,image->colormap+(ssize_t) index,q);
          bit >>= 1;
          if (bit == 0)
            {
              p++;
              bit = 0x80;
            }
          q+=GetPixelChannels(image);
        }
      break;
    case 2:
      for (x=0; x < (ssize_t) image->columns; x++)
        {
          switch (x % 4)
            {
            case 0:
              index=ConstrainColormapIndex(image,(*p >> 6) & 0x3,exception);
              break;
            case 1:
              index=ConstrainColormapIndex(image,(*p >> 4) & 0x3,exception);
              break;
            case 2:
              index=ConstrainColormapIndex(image,(*p >> 2) & 0x3,exception);
              break;
            case 3:
              index=ConstrainColormapIndex(image,(*p) & 0x3,exception);
              p++;
              break;
            }
          SetPixelIndex(image,index,q);
          if (index < image->colors)
            SetPixelViaPixelInfo(image,image->colormap+(ssize_t) index,q);
          q+=GetPixelChannels(image);
        }
      break;
    case 4:
      for (x=0; x < (ssize_t) image->columns; x++)
        {
          if ((x & 0x01) == 0)
            index=ConstrainColormapIndex(image,(*p >> 4) & 0x0f,exception);
          else
            {
              index=ConstrainColormapIndex(image,(*p) & 0x0f,exception);
              p++;
            }
          SetPixelIndex(image,index,q);
          if (index < image->colors)
            SetPixelViaPixelInfo(image,image->colormap+(ssize_t) index,q);
          q+=GetPixelChannels(image);
        }
      break;
    case 8:
      for (x=0; x < (ssize_t) image->columns; x++)
        {
          index=ConstrainColormapIndex(image,*p,exception);
          SetPixelIndex(image,index,q);
          if (index < image->colors)
            SetPixelViaPixelInfo(image,image->colormap+(ssize_t) index,q);
          p++;
          q+=GetPixelChannels(image);
        }
      break;
    case 24:
      for (x=0; x < (ssize_t) image->columns; x++)
        {
          SetPixelRed(image,ScaleCharToQuantum(*p++),q);
          SetPixelGreen(image,ScaleCharToQuantum(*p++),q);
          SetPixelBlue(image,ScaleCharToQuantum(*p++),q);
          q+=GetPixelChannels(image);
        }
      break;
    default:
      return(MagickFalse);
    }
  if (!SyncAuthenticPixels(image,exception))
    return(MagickFalse);
  return(MagickTrue);
}

static int GetCutColors(Image *image,ExceptionInfo *exception)
{
  Quantum
    intensity,
    scale_intensity;

  register const Quantum
    *p;

  ssize_t
    x,
    y;

  intensity=0;
  scale_intensity=ScaleCharToQuantum(16);
  for (y=0; y < (ssize_t) image->rows; y++)
  {
    p=GetVirtualPixels(image,0,y,image->columns,1,exception);
    if (p == (const Quantum *) NULL)
      break;
    for (x=0; x < (ssize_t) image->columns; x++)
    {
      if (intensity < GetPixelRed(image,p))
        intensity=GetPixelRed(image,p);
      if (intensity >= scale_intensity)
        return(255);
      p+=GetPixelChannels(image);
    }
  }
  if (intensity < ScaleCharToQuantum(2))
    return(2);
  if (intensity < ScaleCharToQuantum(16))
    return(16);
  return((int) intensity);
}

static Image *ReadCUTImage(const ImageInfo *image_info,ExceptionInfo *exception)
{
  Image
    *image,
    *palette;

  ImageInfo
    *clone_info;

  MagickBooleanType
    status;

  MagickOffsetType
    offset;

  size_t
    EncodedByte;

  unsigned char
    RunCount,
    RunValue,
    RunCountMasked;

  CUTHeader
    Header;

  CUTPalHeader
    PalHeader;

  ssize_t
    depth,
    i,
    j,
    ldblk;

  unsigned char
    *BImgBuff = NULL,
    *ptrB;

  assert(image_info != (const ImageInfo *) NULL);
  assert(image_info->signature == MagickCoreSignature);
  if (image_info->debug != MagickFalse)
    (void) LogMagickEvent(TraceEvent,GetMagickModule(),"%s",
      image_info->filename);
  assert(exception != (ExceptionInfo *) NULL);
  assert(exception->signature == MagickCoreSignature);
  image=AcquireImage(image_info,exception);
  status=OpenBlob(image_info,image,ReadBinaryBlobMode,exception);
  if (status == MagickFalse)
    {
      image=DestroyImageList(image);
      return((Image *) NULL);
    }
  palette=NULL;
  clone_info=NULL;
  Header.Width=ReadBlobLSBShort(image);
  Header.Height=ReadBlobLSBShort(image);
  Header.Reserved=ReadBlobLSBShort(image);

  if (Header.Width==0 || Header.Height==0 || Header.Reserved!=0)
    ThrowReaderException(CorruptImageError,"ImproperImageHeader");

  EncodedByte=ReadBlobLSBShort(image);
  RunCount=(unsigned char) ReadBlobByte(image);
  RunCountMasked=RunCount & 0x7F;
  ldblk=0;
  while((int) RunCountMasked!=0)
    {
      i=1;
      if((int) RunCount<0x80) i=(ssize_t) RunCountMasked;
      offset=SeekBlob(image,TellBlob(image)+i,SEEK_SET);
      if (offset < 0)
        ThrowReaderException(CorruptImageError,"ImproperImageHeader");
      if(EOFBlob(image) != MagickFalse)
        ThrowReaderException(CorruptImageError,"UnexpectedEndOfFile");
      EncodedByte-=i+1;
      ldblk+=(ssize_t) RunCountMasked;

      RunCount=(unsigned char) ReadBlobByte(image);
      if(EOFBlob(image) != MagickFalse)
        ThrowReaderException(CorruptImageError,"UnexpectedEndOfFile");
      RunCountMasked=RunCount & 0x7F;
    }
  if(EncodedByte!=1)
    ThrowReaderException(CorruptImageError,"ImproperImageHeader");
  i=0;
  if(ldblk==(int) Header.Width)   i=8;
  if(2*ldblk==(int) Header.Width) i=4;
  if(8*ldblk==(int) Header.Width) i=1;
  if(i==0)
    ThrowReaderException(CorruptImageError,"ImproperImageHeader");
  depth=i;

  image->columns=Header.Width;
  image->rows=Header.Height;
  image->depth=8;
  image->colors=(size_t) (GetQuantumRange(1UL*i)+1);

  if (image_info->ping != MagickFalse)
    {
      (void) CloseBlob(image);
      return(GetFirstImageInList(image));
    }
  status=SetImageExtent(image,image->columns,image->rows,exception);
  if (status == MagickFalse)
    return(DestroyImageList(image));

  /* Process palette */
  if ((clone_info=CloneImageInfo(image_info)) == NULL)
    ThrowReaderException(ResourceLimitError,"MemoryAllocationFailed");

  if ((palette=AcquireImage(clone_info,exception))==NULL)
    ThrowReaderException(ResourceLimitError,"MemoryAllocationFailed");

  if (AcquireImageColormap(image,image->colors,exception) == MagickFalse)
    ThrowReaderException(ResourceLimitError,"MemoryAllocationFailed");

  /* Load RLE compressed raster */
  BImgBuff=(unsigned char *) AcquireQuantumMemory((size_t) ldblk,
    sizeof(*BImgBuff));
  if(BImgBuff==NULL)
    ThrowReaderException(ResourceLimitError,"MemoryAllocationFailed");

  offset=SeekBlob(image,6,SEEK_SET);
  if (offset < 0)
    ThrowReaderException(CorruptImageError,"ImproperImageHeader");

  for (i=0; i < (int) Header.Height; i++)
  {
    EncodedByte=ReadBlobLSBShort(image);
    if (EOFBlob(image) != MagickFalse)
      break;

    ptrB=BImgBuff;
    j=ldblk;

    RunCount=(unsigned char) ReadBlobByte(image);
    if (EOFBlob(image) != MagickFalse)
      break;
    RunCountMasked=RunCount & 0x7F;

    while ((int) RunCountMasked != 0)
    {
      if((ssize_t) RunCountMasked>j)
        RunCountMasked=(unsigned char) j;
      if(j==0)
        break;

      if((int) RunCount>0x80)
      {
        RunValue=(unsigned char) ReadBlobByte(image);
        if (EOFBlob(image) != MagickFalse)
          break;
        (void) memset(ptrB,(int) RunValue,(size_t) RunCountMasked);
      }
      else
      {
        if (ReadBlob(image,(size_t) RunCountMasked,ptrB) != (ssize_t) RunCountMasked)
          break;
      }

      ptrB+=(int) RunCountMasked;
      j-=(int) RunCountMasked;

      if (EOFBlob(image) != MagickFalse)
        break;
      RunCount=(unsigned char) ReadBlobByte(image);
      RunCountMasked=RunCount & 0x7F;
    }

    InsertRow(image,depth,BImgBuff,i,exception);
  }
  (void) SyncImage(image,exception);

  if(palette==NULL)
  {
    if ((image->storage_class == PseudoClass) &&
        (SetImageGray(image,exception) != MagickFalse))
    {
      if(GetCutColors(image,exception)==2)
      {
        for (i=0; i < (ssize_t)image->colors; i++)
        {
          register Quantum
            sample;
          sample=ScaleCharToQuantum((unsigned char) i);
          if(image->colormap[i].red!=sample) goto Finish;
          if(image->colormap[i].green!=sample) goto Finish;
          if(image->colormap[i].blue!=sample) goto Finish;
        }

        image->colormap[1].red=image->colormap[1].green=
          image->colormap[1].blue=QuantumRange;
        for (i=0; i < (ssize_t)image->rows; i++)
        {
          register Quantum
            *q;

          q=GetAuthenticPixels(image,0,i,image->columns,1,exception);
          if (q == (Quantum *) NULL)
            break;
          for (j=0; j < (ssize_t)image->columns; j++)
          {
            if (GetPixelRed(image,q) == ScaleCharToQuantum(1))
            {
              SetPixelRed(image,QuantumRange,q);
              SetPixelGreen(image,QuantumRange,q);
              SetPixelBlue(image,QuantumRange,q);
            }
            q+=GetPixelChannels(image);
          }
          if (SyncAuthenticPixels(image,exception) == MagickFalse)
            goto Finish;
        }
      }
    }
  }

Finish:
  if (BImgBuff != NULL)
    BImgBuff=(unsigned char *) RelinquishMagickMemory(BImgBuff);
  if (palette != NULL)
    palette=DestroyImage(palette);
  if (clone_info != NULL)
    clone_info=DestroyImageInfo(clone_info);
  if (EOFBlob(image) != MagickFalse)
    ThrowFileException(exception,CorruptImageError,"UnexpectedEndOfFile",
      image->filename);
  (void) CloseBlob(image);
  return(GetFirstImageInList(image));
}

ModuleExport size_t RegisterCUTImage(void)
{
  MagickInfo
    *entry;

  entry=AcquireMagickInfo("CUT","CUT","DR Halo");
  entry->decoder=(DecodeImageHandler *) ReadCUTImage;
  entry->flags|=CoderDecoderSeekableStreamFlag;
  (void) RegisterMagickInfo(entry);
  return(MagickImageCoderSignature);
}

ModuleExport void UnregisterCUTImage(void)
{
  (void) UnregisterMagickInfo("CUT");
}

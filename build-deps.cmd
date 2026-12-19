@echo off
setlocal
if not "%VSCMD_ARG_TGT_ARCH%"=="x86" exit /b 2
pushd libwebp-1.5.0
if not exist mdobj mkdir mdobj
cl /nologo /MP6 /MD /O2 /I. /c /Fomdobj\ src\dec\*.c src\enc\*.c src\utils\*.c src\dsp\*.c sharpyuv\*.c || exit /b 1
lib /nologo /out:..\libwebp.lib mdobj\*.obj || exit /b 1
popd
pushd freetype-VER-2-13-3
cl /nologo /utf-8 /MP6 /MD /O2 /Iinclude /DFT2_BUILD_LIBRARY /c src/autofit/autofit.c src/base/ftbase.c src/base/ftbbox.c src/base/ftbdf.c src/base/ftbitmap.c src/base/ftcid.c src/base/ftfstype.c src/base/ftgasp.c src/base/ftglyph.c src/base/ftgxval.c src/base/ftinit.c src/base/ftmm.c src/base/ftotval.c src/base/ftpatent.c src/base/ftpfr.c src/base/ftstroke.c src/base/ftsynth.c src/base/fttype1.c src/base/ftwinfnt.c src/bdf/bdf.c src/bzip2/ftbzip2.c src/cache/ftcache.c src/cff/cff.c src/cid/type1cid.c src/gzip/ftgzip.c src/lzw/ftlzw.c src/pcf/pcf.c src/pfr/pfr.c src/psaux/psaux.c src/pshinter/pshinter.c src/psnames/psnames.c src/raster/raster.c src/sdf/sdf.c src/sfnt/sfnt.c src/smooth/smooth.c src/svg/svg.c src/truetype/truetype.c src/type1/type1.c src/type42/type42.c src/winfonts/winfnt.c src\base\ftsystem.c src\base\ftdebug.c || exit /b 1
lib /nologo /out:..\freetype.lib *.obj || exit /b 1
popd
pushd jpeg-9f
if not exist mdobj mkdir mdobj
copy /y jconfig.vc jconfig.h
cl /nologo /MP8 /O2 /MD /c /Fomdobj\ jaricom.c jcomapi.c jutils.c jerror.c jmemmgr.c jmemnobs.c jcapimin.c jcapistd.c jcarith.c jctrans.c jcparam.c jdatadst.c jcinit.c jcmaster.c jcmarker.c jcmainct.c jcprepct.c jccoefct.c jccolor.c jcsample.c jchuff.c jcdctmgr.c jfdctfst.c jfdctflt.c jfdctint.c jdapimin.c jdapistd.c jdarith.c jdtrans.c jdatasrc.c jdmaster.c jdinput.c jdmarker.c jdhuff.c jdmainct.c jdcoefct.c jdpostct.c jddctmgr.c jidctfst.c jidctflt.c jidctint.c jdsample.c jdcolor.c jquant1.c jquant2.c jdmerge.c || exit /b 1
lib /nologo /out:..\libjpeg.lib mdobj\*.obj || exit /b 1
popd

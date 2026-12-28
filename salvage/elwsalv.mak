#################################################################################
#####      The Salvage Yard, an IGM for Planets: TEOS - ELWSALV.DLL         #####
#################################################################################
!include $(WGDEV)\src\gcrules.mak

!if !$d(TEOSKIT)
TEOSKIT = ..\kit
!endif

.path.c = .;$(TEOSKIT);$(TEMPDIR)
PARSEOPTS = $(PARSEOPTS) -I. -I$(TEOSKIT)

!if $(OS) == WNT
DLLLIB = $(DLLLIB) wgserver.lib galgsbl.lib $(TEOSKIT)\lib\wg32\rtspteos.lib
PARSEOPTS = $(PARSEOPTS) -DIS30
!endif

!if $(OS) == WG2
DLLLIB = $(DLLLIB) wgserver.lib galgsbl.lib $(TEOSKIT)\lib\wg2\rtspteos.lib
DEFILE = $(WGLIBDIR)\nodef.def
!endif

OBJFILES = \
     ${TEMPDIR}\igmmod.obj \
     ${TEMPDIR}\salvage.obj

start:              \
     $(GCBUILD)     \
     elwsalv.dll

elwsalv.dll:          \
     $(OBJFILES)    \
     $(DLLLIB)
     $(LINK) $(LIBCMD) @&&|
$(PRODLL) $(OBJFILES)
$(RUNDIR)\$&
$(RUNDIR)\$&
$(DLLLIB) $(LINKDLL)
$(DEFILE)
|

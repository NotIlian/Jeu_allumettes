# Compilateur et options
CC = gcc
CFLAGS = -Wall
CPPFLAGS ?=
LDFLAGS ?=
LIBSDIR ?=
DEPFLAGS = -MMD -MP

# Dossiers a exclure, relativement a la racine (exemple : Old tests)
EXCLUDE_DIRS ?=

# Detection automatique du systeme
ifeq ($(OS),Windows_NT)
    SHELL := cmd.exe
    .SHELLFLAGS := /C
    EXEC = main.exe
    LIBS ?=
    PS = powershell.exe -NoProfile -NonInteractive -Command
else
    SHELL := /bin/sh
    EXEC = main.out
    LIBS ?= -lX11 -lm
endif

.DEFAULT_GOAL := all
.PHONY: all run clean mproper cleanwin mproperwin list

# Ne jamais rechercher les sources ni lire les .d pour un nettoyage seul.
# Une commande comme 'make clean all' conserve la recherche des sources.
CLEAN_GOALS := clean mproper cleanwin mproperwin
NEED_SCAN := yes
ifneq ($(strip $(MAKECMDGOALS)),)
ifeq ($(strip $(filter-out $(CLEAN_GOALS),$(MAKECMDGOALS))),)
    NEED_SCAN := no
endif
endif

ifeq ($(NEED_SCAN),yes)
    # Recherche recursive native : pas de fonction wildcard recursive.
ifeq ($(OS),Windows_NT)
    FILES := $(shell $(PS) "$$ErrorActionPreference='Stop'; $$root=(Get-Location).Path; Get-ChildItem -LiteralPath . -Recurse -File | ForEach-Object { if ($$_.Extension -cin '.c','.h') { $$p=$$_.FullName.Substring($$root.TrimEnd([char]92).Length+1).Replace([char]92,[char]47); if ($$p -notmatch '(^|/)\.') { $$p } } }; Write-Output __SCAN_OK__")
else
    FILES := $(shell find . -type d -name '.*' ! -name . -prune -o -type f ! -name '.*' \( -name '*.c' -o -name '*.h' \) -print && printf '__SCAN_OK__\n')
endif
    ifeq ($(filter __SCAN_OK__,$(FILES)),)
        $(error Echec de la recherche des fichiers C/H)
    endif
    FILES := $(sort $(patsubst ./%,%,$(filter-out __SCAN_OK__,$(FILES))))
    FILES := $(filter-out $(addsuffix /%,$(EXCLUDE_DIRS)),$(FILES))
    SRC := $(filter %.c,$(FILES))
    HDR := $(filter %.h,$(FILES))
    OBJ := $(SRC:.c=.o)
    DEP := $(OBJ:.o=.d)
    INCDIRS := $(sort ./ $(dir $(HDR)))
    INCLUDES := $(addprefix -I,$(INCDIRS))
endif

all: $(EXEC)

%.o: %.c
	$(CC) $(CPPFLAGS) $(INCLUDES) $(CFLAGS) $(DEPFLAGS) -c "$<" -o "$@"

$(EXEC): $(OBJ)
	$(CC) $(LDFLAGS) -o "$@" $^ $(LIBSDIR) $(LIBS)

# Suppression recursive des objets et dependances, meme orphelins.
clean:
ifeq ($(OS),Windows_NT)
	@$(PS) "$$ErrorActionPreference='Stop'; Get-ChildItem -LiteralPath . -Recurse -File | ForEach-Object { if ($$_.Extension -in '.o','.d') { Remove-Item -LiteralPath $$_.FullName -Force } }"
else
	@find . -type d -name '.*' ! -name . -prune -o -type f \( -name '*.o' -o -name '*.d' \) -exec rm -f -- {} +
endif
	@echo Nettoyage termine.

# Nettoyage complet, y compris les executables des deux systemes.
mproper: clean
ifeq ($(OS),Windows_NT)
	@$(PS) "$$ErrorActionPreference='Stop'; foreach ($$f in 'main.exe','main.out') { if (Test-Path -LiteralPath $$f -PathType Leaf) { Remove-Item -LiteralPath $$f -Force } }"
else
	@rm -f -- main.exe main.out
endif
	@echo Nettoyage complet termine.

cleanwin: clean
mproperwin: mproper

run: $(EXEC)
ifeq ($(OS),Windows_NT)
	.\$(EXEC)
else
	./$(EXEC)
endif

# Afficher les fichiers detectes sans compiler.
list:
	@echo Sources : $(SRC)
	@echo Headers : $(HDR)
	@echo Includes : $(INCDIRS)

ifeq ($(NEED_SCAN),yes)
-include $(DEP)
endif

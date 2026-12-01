#!/bin/bash

# /**************************************************************************************/
# /*  Copyright (c) 2025-2026 Ray Den 							*/
# /*  											*/ 
# /*  Permission is hereby granted, free of charge, to any person obtaining a copy 	*/
# /*  of this software and associated documentation files (the "Software"), to deal 	*/
# /*  in the Software without restriction, including without limitation the rights 	*/
# /*  to use, copy, modify, merge, publish, distribute, sublicense, and/or sell 	*/
# /*  copies of the Software, and to permit persons to whom the Software is 		*/
# /*  furnished to do so, subject to the following conditions: 				*/
# /*  											*/ 
# /*  The above copyright notice and this permission notice shall be included in 	*/
# /*  all copies or substantial portions of the Software. 				*/
# /*  											*/ 
# /*  THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR 	*/
# /*  IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY, 		*/
# /*  FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE 	*/
# /*  AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER 		*/
# /*  LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM, 	*/
# /*  OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN 	*/
# /*  THE SOFTWARE. 									*/
# /*  											*/ 
# /**************************************************************************************/

INCLUDE_PATH="-ggdb -I../src/engine/lua/include -I../src/third_party -O3"

LIB_PATH="-L../src/engine/lua/lib -l:liblua.a -lm"
LIBUV_PATH=""
LIBUV_CFLAGS=""
CC="gcc"

# windows version using mingw
# LIB_PATH="-L../src/engine/lua/lib -l:lua54.dll -lm"
# CC="x86_64-w64-mingw32-gcc"

FLAGS="-shared  -fPIC -Wall -Wextra -ggdb"

help(){
	echo "HELP:"
	echo "Usage: $0 [command]"
	echo ""
	echo "Commands:"
	echo "	clean : remove all installed shared librarys and lua files from the system files"
	echo "	clean-conf : remove the default configurations and plugins in home directory be carefull if your configurations are there it will be deleted "
	echo "	compile : compile .c files lua libs to shared libs"
	echo "	install : install .so and .lua files to system files"
	echo "	install-conf : install the default configurations and plugins for tutorial to learn how to work with raymp"
	echo "		-v : verbose flag"
	echo "NOTE:"
	echo "	install and clean command require root privileges"
	exit 1
}

# check if no command was provided or if help is explicitly requested
if [ $# -eq 0 ] || [ "$1" = "-h" ] || [ "$1" = "--help" ] || [ "$1" = "help" ]; then
    help
fi

# check if the user is a root
if [ "$1" = "install" ] || [ "$1" = "clean" ]; then
	if [ "$(id -u)" -ne 0 ]; then
		echo "ERROR: This script must be run as root" >&2
		echo "Try: sudo $0 $*" >&2
		help

	fi
fi

#TODO: create rmp dir to store my libs

LUA_SHARE="/usr/local/share/lua/5.4/rmp"
LUA_LIB="/usr/local/lib/lua/5.4/rmp"

# for lua files
if [ ! -d $LUA_SHARE ]; then
	mkdir -p $LUA_SHARE
fi

# for shared library files
if [ ! -d $LUA_LIB ]; then
	mkdir -p $LUA_LIB
fi

if [[ "$1" == "clean" ]]
then
	echo "[+] cleaning ..."
	if [[ "$2" == "-v" ]]
	then
		set -xe
	fi
	rm "$LUA_LIB/rmpaudio.so"
	rm "$LUA_LIB/keyboard.so"
	rm "$LUA_LIB/rsocket.so"
	rm "$LUA_LIB/sleep.so"
	rm "$LUA_LIB/directory.so"
	rm "$LUA_LIB/window.so"
	rm "$LUA_LIB/platform.so"
	rm "$LUA_LIB/virtualterminalrmp.so"
	rm "$LUA_LIB/uv.so"
	rm "$LUA_LIB/lqueue.so"
	rm "$LUA_LIB/colors.so"

	rm "$LUA_SHARE/promises.lua"
	rm "$LUA_SHARE/future.lua"
	rm "$LUA_SHARE/util.lua"
	rm "$LUA_SHARE/oop.lua"
	rm "$LUA_SHARE/effects.lua"
	rm "$LUA_SHARE/components.lua"

    rm "$LUA_SHARE/rmp.lua"
	rm "$LUA_SHARE/RMPManager.lua"


elif [[ "$1" == "compile" ]]
then
	echo "[+] compiling ..."
	if [[ "$2" == "-v" ]]
	then
		set -xe
	fi

	if command -v pkg-config >/dev/null 2>&1 && pkg-config --exists libuv; then
		LIBUV_PATH="$(pkg-config --libs libuv)"
		LIBUV_CFLAGS="$(pkg-config --cflags libuv)"
	else
		LIBUV_PATH="-L../src/third_party/libuv-package/lib -luv -lpthread -ldl"
		LIBUV_CFLAGS="-I../src/third_party/libuv-package/include"
	fi

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/rmpaudio.so ../src/engine/core/src/rmpaudio.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/virtualterminalrmp.so ../src/engine/core/src/virtualterminalrmp.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/keyboard.so ../src/engine/core/src/keyboard.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/sleep.so ../src/engine/core/src/sleep.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/platform.so ../src/engine/core/src/platform.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/directory.so ../src/engine/core/src/directory.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/window.so ../src/engine/core/src/window.c \
		$INCLUDE_PATH	\
		$LIB_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/rsocket.so ../src/engine/core/src/rsocket.c \
		$INCLUDE_PATH	\
		$LIB_PATH
		
	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/uv.so ../src/engine/core/src/uv.c \
		$INCLUDE_PATH	\
		$LIBUV_CFLAGS \
		$LIB_PATH \
		$LIBUV_PATH

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/lqueue.so ../src/engine/core/src/lqueue.c \
		$INCLUDE_PATH	\
		$LIB_PATH \

	$CC \
		$FLAGS\
		-o ../src/engine/core/lib/colors.so ../src/engine/core/src/colors.c \
		$INCLUDE_PATH	\
		$LIB_PATH \

	$CC \
		-Wall \
		-Wextra \
		-Wunused-variable\
		../main.c\
		-o ../rmp \
		-I ../src/engine \
		$INCLUDE_PATH	\
		$LIB_PATH

elif [[ "$1" == "install" ]]
then
	echo "[+] Installing ..."
	if [[ "$2" == "-v" ]]
	then
		set -xe
	fi


	cp ../src/engine/core/lib/rmpaudio.so $LUA_LIB
	cp ../src/engine/core/lib/keyboard.so $LUA_LIB
	cp ../src/engine/core/lib/rsocket.so $LUA_LIB
	cp ../src/engine/core/lib/sleep.so $LUA_LIB
    cp ../src/engine/core/lib/directory.so $LUA_LIB
    cp ../src/engine/core/lib/window.so $LUA_LIB
	cp ../src/engine/core/lib/platform.so $LUA_LIB
	cp ../src/engine/core/lib/virtualterminalrmp.so $LUA_LIB
	cp ../src/engine/core/lib/uv.so $LUA_LIB
	cp ../src/engine/core/lib/lqueue.so $LUA_LIB
	cp ../src/engine/core/lib/colors.so $LUA_LIB

	# install the local plugins and themes if the configuration dir not found on home dir
	cp -r ../src/engine/builtin/ $LUA_SHARE

	cp ../src/promises.lua 		            $LUA_SHARE
	cp ../src/future.lua 		            $LUA_SHARE
	cp ../src/util.lua 		                $LUA_SHARE
	cp ../src/oop.lua 		                $LUA_SHARE
    cp ../src/components.lua 	            $LUA_SHARE
    cp ../src/effects.lua 		            $LUA_SHARE

	cp ../src/engine/RMPManager.lua 		$LUA_SHARE
	cp ../src/engine/core/rmp.lua 	        $LUA_SHARE
	# cp ../rmp /bin


elif [[ "$1" == "install-conf" ]]
then
	echo "[+] Installing configuration ..."
    if [[ "$2" == "-v" ]]
    then
        set -xe
    fi

    cp -r ../conf/.rmp_builtin/ "$HOME/.rmp/"
    # check if the rmp configuration folder are not found 
    # it will create one and install the default configurations with tutorial
  #   if [ ! -d "$HOME/.rmp" ]; then
  #       mkdir -p "$HOME/.rmp"
		# mkdir -p "$HOME/.rmp/themes"
		# mkdir -p "$HOME/.rmp/plugins"
		#
  #       cp ../src/engine/builtin/init.lua "$HOME/.rmp"
  #       cp ../src/engine/builtin/themes/tutorial.lua "$HOME/.rmp/themes"
  #       cp -r ../src/engine/builtin/plugins/tutorial_rmp/ "$HOME/.rmp/plugins"
  #       cp ../src/engine/builtin/plugins/digital_clock_with_effects.lua "$HOME/.rmp/plugins"
  #   fi
elif [[ "$1" == "clean-conf" ]]
then
	echo "[+] removing configuration ..."
    if [[ "$2" == "-v" ]]
    then
        set -xe
    fi
    if [ ! -d "$HOME/.rmp" ]; then
        rm -rf "$HOME/.rmp/"
    fi
else
	echo "[-] there's no subcommand $1"
	help
fi

#!/bin/bash
# install_deps.sh - Installa le dipendenze per buildare Vision OS su Ubuntu (senza QEMU)
#!/bin/bash

echo "=== Installazione dipendenze per VisionOS ==="

# Rileva la distribuzione Linux
if [ -f /etc/os-release ]; then
    . /etc/os-release
    OS=$NAME
else
    echo "Non posso determinare la distribuzione Linux."
    exit 1
fi

echo "Sistema operativo rilevato: $OS"

# Installa dipendenze base
case "$OS" in
    "Ubuntu"*|"Debian"*)
        echo "=== Installazione dipendenze per Ubuntu/Debian ==="
        sudo apt-get update
        sudo apt-get install -y build-essential bison flex libgmp3-dev \
                           libmpc-dev libmpfr-dev texinfo grub-common \
                           xorriso grub-pc-bin qemu-system-x86
        ;;
    "Fedora"*)
        echo "=== Installazione dipendenze per Fedora ==="
        sudo dnf install -y gcc gcc-c++ make bison flex gmp-devel \
                       libmpc-devel mpfr-devel texinfo grub2-tools \
                       xorriso qemu-system-x86
        ;;
    "Arch"*)
        echo "=== Installazione dipendenze per Arch Linux ==="
        sudo pacman -Sy --needed base-devel bison flex gmp libmpc mpfr \
                        texinfo grub libisoburn qemu
        ;;
    *)
        echo "Distribuzione non supportata: $OS"
        echo "Installa manualmente: gcc, bison, flex, gmp, mpc, mpfr, texinfo, grub, xorriso, qemu"
        exit 1
        ;;
esac

echo "=== Installazione cross-compiler x86_64-elf ==="
echo "Vuoi installare il cross-compiler? Questo potrebbe richiedere tempo. (s/n)"
read -r response
if [[ "$response" =~ ^([sS])$ ]]; then
    # Crea cartella per i sorgenti
    mkdir -p ~/src
    cd ~/src
    
    # Imposta versioni
    BINUTILS_VERSION="2.38"
    GCC_VERSION="11.2.0"
    
    # Download e build binutils
    if [ ! -d "binutils-${BINUTILS_VERSION}" ]; then
        echo "=== Download binutils ${BINUTILS_VERSION} ==="
        wget https://ftp.gnu.org/gnu/binutils/binutils-${BINUTILS_VERSION}.tar.gz
        tar -xf binutils-${BINUTILS_VERSION}.tar.gz
    fi
    
    # Compila binutils
    echo "=== Compilazione binutils ${BINUTILS_VERSION} ==="
    mkdir -p build-binutils
    cd build-binutils
    ../binutils-${BINUTILS_VERSION}/configure --target=x86_64-elf --prefix=/usr/local \
        --with-sysroot --disable-nls --disable-werror
    make -j$(nproc)
    sudo make install
    cd ..
    
    # Download e build GCC
    if [ ! -d "gcc-${GCC_VERSION}" ]; then
        echo "=== Download GCC ${GCC_VERSION} ==="
        wget https://ftp.gnu.org/gnu/gcc/gcc-${GCC_VERSION}/gcc-${GCC_VERSION}.tar.gz
        tar -xf gcc-${GCC_VERSION}.tar.gz
    fi
    
    # Compila GCC
    echo "=== Compilazione GCC ${GCC_VERSION} ==="
    mkdir -p build-gcc
    cd build-gcc
    ../gcc-${GCC_VERSION}/configure --target=x86_64-elf --prefix=/usr/local \
        --disable-nls --enable-languages=c,c++ --without-headers
    make -j$(nproc) all-gcc
    make -j$(nproc) all-target-libgcc
    sudo make install-gcc
    sudo make install-target-libgcc
    cd ..
fi

echo "=== Installazione dipendenze completata ==="
echo "Ora puoi compilare VisionOS con 'make' o './build.sh'"
sudo apt update
sudo apt install -y build-essential gcc-multilib make grub-pc-bin xorriso mtools

# Toolchain cross-compiler x86_64-elf-gcc
sudo apt install -y gcc-x86-64-linux-gnu binutils-x86-64-linux-gnu

echo "\nDipendenze installate. Assicurati che x86_64-elf-gcc sia nel PATH, oppure usa gcc-x86-64-linux-gnu come cross-compiler."

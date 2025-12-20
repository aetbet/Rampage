# Rampage

Befaco Rampage (The VCV Rack version) for [SuperCollider](https://supercollider.github.io/).

[The original source code](https://github.com/VCVRack/Befaco) is copyright © 2019-2021 [VCV](https://vcvrack.com/) and contributors.

[The original documentation](https://www.befaco.org/rampage-2/) for details.

## Installation
- Download the pre-build binary from the [release page](https://github.com/aetbet/Rampage/releases).
- Extract the archive and place the contents in the SuperCollider Extensions folder.

**The macOS binary is not signed**, so it may be necessary to remove the quarantine attribute.
```bash
xattr -rd com.apple.quarantine /path/to/Rampage/
```
## Building
- Get [the SuperCollider source code](https://github.com/supercollider/supercollider).
- Clone this repository.
```bash
git clone https://github.com/aetbet/Rampage.git
```
- Build.
```bash
cd Rampage
mkdir build && cd build
cmake .. -DSC_PATH="/path/to/SC/sources/" -DCMAKE_BUILD_TYPE="Release"
make install
```
For example, `-DSC_PATH="/usr/local/include/supercollider"`, the folder `Rampage` would be created in the `build` folder. Specify an install directory with `-DCMAKE_INSTALL_PREFIX="/path/to/install/"` if necessary.
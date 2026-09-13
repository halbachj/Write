# Write #

Cross-platform (Windows, Mac, Linux, iOS, Android) application for handwritten notes.

[styluslabs.com](http://styluslabs.com) | [Help](http://styluslabs.com/write/Help.html) | [FAQ](http://styluslabs.com/faq)

<img alt="Screenshot" src="https://github.com/user-attachments/assets/cc3f1690-073b-4c0e-81ce-f1b4e5ff9fff" width="768">

## Pen Button Radial Menu ##

On supported Android styluses, set **Input > Pen button tool** to **Tool menu**. While drawing, press the pen button to cancel the current stroke and open the radial menu at the pen position. Drag to an item and release the button to select it.

The menu provides Eraser, Select, Insert Space, Bookmark, and Undo. Tool choices become the active tool; Undo runs the existing document Undo command.

## PDF Import ##

Use **Document > Import PDF...** to create a new Write document from a PDF. Imported pages are converted to SVG vectors, with text emitted as paths for consistent appearance across devices. Images already present in a PDF remain images; Write does not rasterize the page as a whole.

Imported PDF content is an immutable background layer. Draw and annotate normally above it, and use Write's existing page controls to insert editable handwritten pages anywhere in the document. Save the result as a Write document and export a combined PDF when needed; importing does not modify the original PDF file.


## Building ##

Checkout: `git clone --recurse-submodules https://github.com/styluslabs/Write`

To build executable `syncscribble/Release/Write`:
* Linux: `cd syncscribble && make USE_SYSTEM_SDL=1`; On Debian/Ubuntu, `apt install build-essential libsdl2-dev`.  Copy fonts from scribbleres/fonts to syncscribble/Release before running Write.
* Android (on Linux): `cd syncscribble/android && ./gww installRelease`; to install Android SDK and NDK, run `gww --install-sdk`
* iOS:
 * build SDL: `cd SDL && git checkout write-mac && make -f ../scribbleres/SDL-Makefile.ios`
 * see [nanovgXC readme](https://github.com/styluslabs/nanovgXC?tab=readme-ov-file#example-app) for setup and then run `cd syncscribble && make` or use the [Xcode project](xcode/Write).
* macOS: `cd syncscribble && make MACOS=1`
* Windows:
 * install Visual Studio (free Community Edition is fine) and [GNU make for Windows](http://www.equation.com/servlet/equation.cmd?fa=make), ensuring it is available in the path
 * in `syncscribble/Makefile`, set `DEPENDBASE` to the parent folder containing all dependencies that `make` should track
 * build SDL: `cd SDL && git checkout write-win && make -f ../scribbleres/SDL-Makefile.msvc`
 * open a Visual Studio command prompt (from the Start Menu) and run `cd syncscribble && make`


## Contributing ##

Contributions are welcome, but please open an issue or discussion before starting on major changes.

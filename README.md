# heic-8bi

Open HEIC and HEIF still photos in Adobe Photoshop CS6 on Windows with **File → Open**. The plug-in uses Windows Imaging Component to decode the photo locally and hands Photoshop an editable 8-bit RGB document. It creates no intermediate file.

**Version 0.1.0 · Windows x64 · Import only**

[**Download the Windows plug-in (.zip)**](https://github.com/joebillman/heic-8bi/releases/download/v0.1.0/heic-8bi-0.1.0-win64.zip) · [Release notes and checksums](https://github.com/joebillman/heic-8bi/releases/tag/v0.1.0)

## Install

1. Check that you use the **64-bit** edition of CS6. Install [HEIF Image Extensions](https://apps.microsoft.com/detail/9pmmsr1cgpwg) and, for HEVC photos, [HEVC Video Extensions](https://apps.microsoft.com/detail/9nmzlz57r3t7) from Microsoft if needed. Microsoft may charge for HEVC.
2. Quit Photoshop. Extract the Windows ZIP and copy only `HEIC.8bi` into `C:\Program Files\Adobe\Adobe Photoshop CS6 (64 Bit)\Plug-ins\`. Windows may require administrator rights.
3. Restart Photoshop. Choose **File → Open** and select one or more `.heic` or `.heif` photos. Use **File → Save As** to save edits as PSD, TIFF or another supported format.

Alternatively, put the file in a dedicated folder you trust. In **Edit → Preferences → Plug-Ins**, enable **Additional Plug-Ins Folder**, select that folder and restart. Keep any existing folder setting if other plug-ins rely on it. Install only one copy. To remove the reader, quit Photoshop and remove `HEIC.8bi`. Disable the extra folder if you enabled it solely for this reader.

## What to expect

- The reader imports frame zero at the dimensions and orientation reported by the Windows decoder. It sets print resolution to 72 ppi without resampling.
- Only 8-bit RGB output is supported. Alpha, embedded profiles, EXIF, HDR gain maps, depth, additional frames and motion are omitted. Wide-gamut colors may look different.
- Some HEIF encodings fail with the Windows decoder. A 10-bit HEIF sample failed during local testing. AVIF and HEIC export are unsupported.
- Limits are 256 MiB per input file, 30,000 pixels per side and 100 megapixels. The reader holds the compressed file and an RGB buffer in memory during decoding.
- CS6 can ask whether to save a newly imported document even if you have made no edits. Choose **No** to close without saving, or **Save As** to keep a separate copy.

**Troubleshooting** — Check **Help → System Info** for `HEIC / HEIF` under optional and third-party plug-ins. If absent, check the folder and application architecture, then restart. If the reader is listed but a file won't open, try the same file in Windows Photos and check both codecs. A damaged or unsupported file can trigger a generic format error in CS6.

## Build and test

Use Windows x64, PowerShell and [Zig 0.14.1](https://ziglang.org/download/) as the C compiler and Windows resource compiler. No Adobe SDK files or codec binaries are bundled or required at build time. From the source directory, with Zig on PATH, run

```powershell
.\build.ps1
.\tests\run.ps1
```

You can also supply an absolute compiler path with `-Zig 'C:\tools\zig\zig.exe'`. The output is `build\Plug-ins\HEIC.8bi`. The tests run against that exact binary without launching Photoshop.

The first run downloads three SHA-256 checked samples from [libheif](https://github.com/strukturag/libheif/tree/12a259a5882dd99d45ec5fc77e296a3b620d1e2e/examples) and [pillow-heif](https://github.com/bigcat88/pillow_heif/tree/43c45d46a2f8d1fa89a47bedf9a988b3a684cc4e/tests/images) to `build\fixtures`. Run `.\tests\run.ps1 -Offline` to reuse them. The tests check registration, dimensions, pixel layout, repeated reads, cancellation cleanup, file position, unchanged source hashes and rejection of malformed inputs. They require the Windows codecs in the account running them.

For a manual check, install the build and open `example.heic`, `RGB_8__29x100.heif` and `arrow.heic` together. Expect three RGB/8 tabs, a landscape town scene and an upright arrow. Save the arrow as a separate PSD and verify 3024 × 4032 pixels. This checks the host's actual calling convention, which the test harness alone cannot verify.

## Compatibility and contributions

Tested on Windows 10 build 19045 with Photoshop CS6 Extended 13.0.1 x64, HEIF Image Extensions 1.2.70.0 and HEVC Video Extensions 2.4.171.0. Other Photoshop and Windows versions are unverified. No 32-bit or macOS build is provided.

For bug reports, include application, OS and codec versions, the exact message and whether Windows Photos opens the file. Only share samples you have permission to publish. For changes to the format interface, run both the automated and manual checks above.

The implementation uses a minimal declaration of the [format module interface](https://adobesdk.neocities.org/pluginsdk/documentation/html/struct_format_record) and the [Windows HEIF codec](https://learn.microsoft.com/en-us/windows/win32/wic/heif-codec). See [LICENSE](LICENSE) for the MIT license covering this project's code. External codecs and test images retain their own terms. This independent project is unaffiliated with Adobe or Microsoft.

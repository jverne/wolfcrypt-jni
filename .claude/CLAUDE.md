# WolfSSL/Crypt for SOP

## Overview

- Forked repo hosted at https://github.com/jverne/wolfcrypt-jni
- Project should use the commercial FIPS-140-X source located in `~/Projects/SLNX-CPP-Libraries/WolfSSL`; this should be updated to `wolfssl-5.9.2-commercial-fips-linuxv5.2.1` 
- Current SmartSDK Developer's documentation is host here `file:///C:/Users/jverne.GSE/Documents/SmartSdk_DevKit_R2609/doc/en/`
- See `common/110-10-0100.htm` for the full specifications for each generation.
   - The next generation G4, 64-bit only arm64-v8a platform, not yet releases, will also need to be supported in the future.
   - Only deliver the arm64-v8a and armeabi-v7a libraries when assembling the NDK; there is no
    emulator where can use any other library arch.
- See `common/120-05-0100.htm` for the NDK specification.
- We will target Extended Security Firmware (ESF) devices, which means only G2.5, G3, and G3.5 devices
    G3.5 devices are to be released in the future. The full Android spec for that is unknown
- Multi-generation support was carefully determnined with a fair amount of "desugaring" and trial-and-error.
- Current project represents a "v1.0.0" attempt at an Android/SOP application that builds and links against WolfSSL/WolfCrypt via JNI/NDK and proves that its Provider self-check works.
- Reference library repos that this project can use and also be published alongside:
   - Various "commons" routines for SOP development: `~/Projects/CommonsLib
- Also see `~/Projects/BuildEnv/Gradle` for `ricoh.grade`
    - See other Projects like ~/Projects/CAC-SOP/CAC` for how this and `ricohGradleDir` is used to automate creating an SOP-ready application.
- The target devices are Android based but not really Android
    - `adb` is not available in most cases
    - Installable packages are an APK combined into a zipfile along with a "DALP" file that is signed (manually for now) before provided to a web-based installer on the device

## Project Scope

1. Update current project to build and link with WolfSSL v5.9.2 as a FIPS Provider, and prove the self-check still works.
   - The current fork is very out of date, so merging the current fork with the current chosen (if possible) WolfSSL hosted repo is a priority.
2. Abstract this fork into first-class library (or library and test harness app) project so the NDK library can be versioned, published, and shared via our Artifactory server.
   - The idea is to create a SOP/Android APK library that can be used by any app that needs a FIPS-140-X crypto Provider.
   - The primary consumer of this library will be `~/Projects/CAC-SOP`, specifically where we currently add Certicom as the FIPS-140-X Provider
   - Even though the "Custom Auth" service app does not use FIPS-140-X right now, the assumption is that we will want to be able to prove that the Provider used in that app is also FIPS compliant.

## Rules

- Do not commit without explicit permission
- Do not annotate commits with Claude authorship

## TBD

- This library may only be used for applications deployed to devices installed with enhanced "ESF" firware that guarantees FIPS-140-X for data at rest. A runtime check will be used to either use the FIPS Provider or fall-back to the default Provider.
- The models and panel generation that will be target by this library may be adjusted. For now all 3 shipping generations can be test devices, with future G4 support being sure in the next year or so.

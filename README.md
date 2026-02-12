<!--
Copyright (c) 2025 LG Electronics, Inc.

Licensed under the Apache License, Version 2.0 (the "License");
you may not use this file except in compliance with the License.
You may obtain a copy of the License at

http://www.apache.org/licenses/LICENSE-2.0

Unless required by applicable law or agreed to in writing, software
distributed under the License is distributed on an "AS IS" BASIS,
WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
See the License for the specific language governing permissions and
limitations under the License.

SPDX-License-Identifier: Apache-2.0
-->

<!-- omit from toc -->
# oscms-coer-explorer

This is a "cheap and cheerful" utility for exploring captured COER packets which can be useful when debugging or developing new concrete implementations of the CODECs abstract API. Indeed, it is an outgrowth of several quick and dirty programs used during the development of the ASN1C imlpementation which comes with the standard OpenSCMS stack.

It is tightly bound to the ASN1C codecs, with deep internal knowledge of that implementation. As such, it can not easily be ported to a different version of the bridge. To achieve this, it links to the static version of the oscms-codecs-bridge library, which makes all the otherwise hidden symbols from all levels of the stack available to the program.

A typical usage is to capture an exchange in Wireshark, extract the encoded SPDUs, and then iteratively decode them. Another valuable usage is for checking interoperability. For example, encoding an SPDU with a new API implementation, saving it to a file, and then using the explorer to see if it can decode it successfully. Alternatively, you can capture something sent by an EE and decode it with the explorer, then use that understanding to help you debug the decoding side of your own API implementation.

<!-- omit from toc -->
## Table of Contents

- [Development](#development)
  - [Installing Dependencies](#installing-dependencies)
  - [Using Docker](#using-docker)
  - [Getting the Code](#getting-the-code)
  - [Building the code](#building-the-code)
- [Contributing](#contributing)
- [License](#license)

## Development

We assume a debian-based development environment, ideally Ubuntu 24.04 or newer.

### Installing Dependencies

The following libraries need to be installed on your development machine.

```bash
sudo apt install -y \
    libzip-dev \
    libssl-dev \
    libcurl4-openssl-dev
```

You will also need a set of tools

```bash
sudo apt-get -qy install \
    build-essential \
    clang-format-18 \
    cmake \
    cppcheck \
    curl \
    gengetopt \
    git \
    gzip \
    valgrind \
    wget
```

### Using Docker

Alternatively, you can use the docker file provided in the [oscms-ci-docker](https://github.com/OpenSCMS/oscms-ci-docker) repository. This is the image used for all CI jobs for the C-language repositories during the initial development.

Clone the repository and build the image as follows

```bash
git clone git@github.com:OpenSCMS/oscms-ci-docker.git
cd oscms-ci-docker
docker build -t oscms-ci-docker . -f openscms-ci.dockerfile
```

Now change to the directory where you cloned this repository and run the container thus

```bash
docker run -ti --rm --volume $PWD:/WORK --user $(id -u):$(id -g) \
       oscms-ci-docker
```

This will place you in a `bash` shell within the container, with your cloned source available at `/WORK`. Your user inside the container will have the same group and user id as on your host, so any changes you make will have the correct permissions.

It should also be possible to use this image as a `VS Code` development container. The development team has not used it in this way, so if it doesn't work ... contributions are welcome.

### Getting the Code

The Open SCMS stack makes heavy use of submodules. Therefore, the clone command should ensure it pulls down all sub modules as follows.

```bash
git clone --recurse-submodules git@github.com:OpenSCMS/oscms-coer-explorer.git
```

Obviously, replace the URL with your own if you are cloning a fork.

Due to the use of relative submodule paths, if you are going to fork one repository you will need to fork them all. The alternative is for you to modify the paths in `.gitmodules`, but **DO NOT** commit these changes. Such a pull request will not be accepted.

The list of repositories, and their relative submodule dependencies is as follows

- [oscms-coer-exporer](<https://github.com/OpenSCMS/oscms-coer-explorer>)
  - [oscms-codecs-bridge](<https://github.com/OpenSCMS/oscms-codecs-bridge>)
    - [oscms-asn1c-codecs](<https://github.com/OpenSCMS/oscms-asn1c-codecs>)
      - [oscms-codecs-api](<https://github.com/OpenSCMS/oscms-codecs-api>)
      - [oscms-asn1c-generated](<https://github.com/OpenSCMS/oscms-asn1c-generated>)
        - [etsi_ts103097-asn](<https://github.com/OpenSCMS/etsi_ts103097-asn>)
        - [ieee1609dot2dot1-asn](<https://github.com/OpenSCMS/ieee1609dot2dot1-asn>)

### Building the code

All C code is built using `CMake` and the `CMake` scripts will enforce out-of-source builds.

After cloning, create a build directory. We usually use `BUILD` directly in the repository root (it's included in the `.gitignore`), but feel free to put it anywhere convenient.

Change to your build directory and configure and build as follows

```bash
cmake .. # Or the path to your repository root
make
```

This will compile and link a Debug build and include all unit tests.

The CMake script supports a common set of options and command line definitions.

| Option | Default | Description |
| :--- | :--- | :--- |
| CMAKE_BUILD_TYPE | Debug | Defines the build type. Acceptable values are Debug or Release. This primarily affects debug symbols and optimization levels. |
| EXTRA_MEMCHECK_OPTIONS | empty | Allows the specification of additional arguments to `valgrind`|
| RUN_CPPCHECK | On | Enables or disables running `cppcheck` on all code during the build. |

## Contributing

Contributions are welcome. Please see the [CONTRIBUTING file](https://github.com/OpenSCMS/.github/blob/main/CONTRIBUTING.md) for details, including the Code of Conduct and C Style Guide.

## License

This project is licensed under the Apache-2.0 License. See the [LICENSE file](./LICENSE) for details.

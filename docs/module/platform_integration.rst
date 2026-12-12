..
   # *******************************************************************************
   # Copyright (c) 2026 Contributors to the Eclipse Foundation
   #
   # See the NOTICE file(s) distributed with this work for additional
   # information regarding copyright ownership.
   #
   # This program and the accompanying materials are made available under the
   # terms of the Apache License Version 2.0 which is available at
   # https://www.apache.org/licenses/LICENSE-2.0
   #
   # SPDX-License-Identifier: Apache-2.0
   # *******************************************************************************

Platform integration
====================

.. warning::

   The Core binding draft replaces the gateway with a loopback-only demonstration host. The
   reference integration and showcase described here require the gateway integration branch and
   cannot run with this draft. QNX is not supported by this pin.

This guide uses the `S-CORE reference integration <https://github.com/eclipse-score/reference_integration>`_
to run the diagnostics stack on Linux or QNX, including on a Raspberry Pi. It describes the
development showcase, not a production deployment. The gateway, CDA and example client are
prototypes.

The reference integration separates the OS image, platform binaries and showcases. The platform
bundle installs ``opensovd-gateway``, ``opensovd-cda`` and ``sovd-client`` under
``/usr/bin/diagnostics``. It does not install a CDA configuration or ECU databases and does not
start diagnostics at boot. The showcase supplies its own configuration and simulator databases,
starts the CDA and gateway, checks them, and stops them. See the
`platform deployment README <https://github.com/eclipse-score/reference_integration/blob/main/deploy/README.md>`_
and `showcase configuration <https://github.com/eclipse-score/reference_integration/blob/main/showcases/diagnostics/diagnostics.score.json>`_.

.. warning::

   Use an isolated, trusted test network. The showcase gateway listens on all interfaces at port
   7690 and uses development credentials; the Linux CDA configuration sends DoIP discovery
   broadcasts. Do not expose this configuration to untrusted clients or use it as a production
   security configuration.

Raspberry Pi 4: build and run the showcase
------------------------------------------

1. Prepare a Pi running 64-bit Linux, such as Raspberry Pi OS Lite Bookworm or newer, with SSH
   enabled. The reference integration requires glibc 2.31 or newer and GCC 12 or newer
   ``libstdc++`` for its Linux aarch64 archives. See its
   `Raspberry Pi instructions <https://github.com/eclipse-score/reference_integration/blob/main/deploy/README.md#linux-aarch64-eg-raspberry-pi-4>`_
   for OS requirements. The Pi needs a network route for the CDA's broadcast discovery.

2. Obtain matching platform and showcase archives from the same
   `reference integration release <https://github.com/eclipse-score/reference_integration/releases>`_,
   if that release provides ``score-platform-linux-aarch64.tar.gz`` and
   ``score-showcases-linux-aarch64.tar.gz``. Check the release's diagnostics version as well:
   older releases may not contain the stack described here. If suitable archives are unavailable,
   build both from a reference integration revision containing the diagnostics showcase. On an
   x86_64 Ubuntu build host, follow its
   `build prerequisites <https://github.com/eclipse-score/reference_integration#prerequisites>`_
   and `aarch64 cross-build instructions <https://github.com/eclipse-score/reference_integration#run-showcases-on-raspberry-pi-linux-aarch64>`_:

   .. code-block:: sh

      git clone https://github.com/eclipse-score/reference_integration.git
      cd reference_integration
      sudo apt-get install -y gcc-aarch64-linux-gnu libc6-dev-arm64-cross
      bazel build --config=linux-aarch64 //deploy:platform_tar //showcases:showcases_pkg_tar
      bazel cquery --config=linux-aarch64 --output=files //deploy:platform_tar
      bazel cquery --config=linux-aarch64 --output=files //showcases:showcases_pkg_tar

   The last two commands print the build outputs to copy to the Pi. Keep both archives from
   the same revision; their names may differ from the release asset names.

3. Copy the archives to the Pi and install them there. Substitute their actual filenames below.
   They unpack relative to ``/`` and can overwrite existing files; use a test system and inspect
   the archives before installation. If the image already contains the intended S-CORE platform,
   install only the matching showcase archive to test the platform already on the image.

   .. code-block:: sh

      tar -tf <platform-archive> | head
      tar -tf <showcases-archive> | head
      sudo tar -xf <platform-archive> -C /
      sudo tar -xf <showcases-archive> -C /

4. On the Pi, run the diagnostics showcase:

   .. code-block:: sh

      sudo /showcases/bin/cli --examples 'Diagnostics Stack'

   Success includes ``diagnostics_check: PASSED``. The check queries
   ``http://127.0.0.1:7690/sovd/v1`` and requires both ``score-diagnostics`` and ``sovd2uds``
   in the app list: this checks that the gateway answers and forwards discovery to the CDA. The
   check can wait up to 120 seconds for startup. On failure, inspect the CLI output for
   ``diagnostics_check: FAILED``, verify that the binaries and showcase files are installed, port
   7690 is free, and a broadcast route exists. See the
   `check script <https://github.com/eclipse-score/reference_integration/blob/main/showcases/diagnostics/check.sh>`_
   and `CDA configuration <https://github.com/eclipse-score/reference_integration/blob/main/showcases/diagnostics/cda-config.toml>`_.

The showcase has no ECU attached: a passing app-list check does **not** verify communication with
an ECU, UDS operations, fault reporting, or a hardware-specific deployment. The reference
integration's `diagnostics platform test <https://github.com/eclipse-score/reference_integration/blob/main/platform_integration_tests/diagnostics/test_diagnostics_showcase.py>`_
checks this showcase on Linux and QNX x86_64; it is not evidence that the Pi was tested.
For a real vehicle, provide suitable ECU databases, network and CDA configuration, lifecycle
management and security controls. The showcase's simulator settings are test data, not a
vehicle configuration.

QNX aarch64 and Raspberry Pi
----------------------------

The reference integration defines a QNX aarch64 image whose platform and showcase bundles include
the diagnostics binaries, configuration and databases. Its
`QNX workflow <https://github.com/eclipse-score/reference_integration/blob/main/.github/workflows/build_and_test_qnx.yml>`_
builds the aarch64 image, while the diagnostics platform test selects Linux and QNX x86_64 targets.
The image build configuration is not itself a diagnostics runtime test on a Pi.

With a licensed QNX SDP 8.0.0, use the reference integration's
`QNX aarch64 instructions <https://github.com/eclipse-score/reference_integration#build-and-deploy-showcases-on-raspberry-pi-qnx-aarch64>`_
to build the image:

.. code-block:: sh

   bazel build --config=qnx-aarch64 //images/qnx_aarch64:image

The default image uses QEMU-specific startup, console and network drivers. Running it on a
physical Pi requires the appropriate QNX Raspberry Pi BSP and board-specific boot, load address
and drivers; see the image's
`build file <https://github.com/eclipse-score/reference_integration/blob/main/images/qnx_aarch64/build/init.build>`_.
After adapting and booting the image, run ``/showcases/bin/cli --examples 'Diagnostics Stack'``
on the target and check for ``diagnostics_check: PASSED``, as above. The
`QNX CDA configuration <https://github.com/eclipse-score/reference_integration/blob/main/showcases/diagnostics/cda-config-qnx.toml>`_
uses ``VamOnly`` discovery rather than the Linux showcase's broadcast discovery. Reference QNX
images use development access settings; keep them on an isolated test network.

The standalone diagnostics repository documents a separate limitation in its shared crate index
for QNX dependency generation; see its
`toolchain notes <https://github.com/eclipse-score/diagnostics/blob/main/README.md#-toolchain-architecture>`_.
Check the selected diagnostics revision and the reference integration build results before
assuming a particular combination builds or runs.

Other images and further reading
--------------------------------

The `U-Boot images guide <https://github.com/eclipse-score/os_images/blob/main/UBOOT_IMAGES.md>`_
and `Pi 4 boot image README <https://github.com/eclipse-score/os_images/blob/main/score/platforms/rpi4/README.md>`_
describe an alternative boot chain, not an OS or a diagnostics package: the Pi 4 boot image on
the SD card boots a compatible OS from separate storage. It is not required for the Raspberry Pi
OS procedure above.

For component details see :doc:`../components/sovd_gateway/index`,
:doc:`../components/cda/index`, :doc:`../components/uds_data_bridge/index`,
:doc:`../components/fault_lib/index` and :doc:`../components/fault_manager/index`.
The fault library and manager are specified but not implemented in this repository.

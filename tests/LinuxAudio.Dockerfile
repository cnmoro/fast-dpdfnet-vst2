FROM ubuntu:24.04
ENV DEBIAN_FRONTEND=noninteractive
RUN apt-get update && apt-get install -y --no-install-recommends \
    pulseaudio pulseaudio-utils pipewire pipewire-bin pipewire-pulse \
    libpipewire-0.3-modules libspa-0.2-modules wireplumber dbus python3 python3-numpy \
    && rm -rf /var/lib/apt/lists/*

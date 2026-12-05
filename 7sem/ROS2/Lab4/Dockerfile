FROM ros:jazzy-ros-base
SHELL ["/bin/bash", "-c"]

RUN apt-get update && apt-get install -y \
    build-essential \
    cmake \
    git \
    python3-colcon-common-extensions \
    libgtest-dev \
    libgmock-dev \
    ros-jazzy-ament-cmake-gtest \
    ros-jazzy-ament-cmake-gmock \
    ros-jazzy-rtest \
    ros-jazzy-std-srvs \
    && rm -rf /var/lib/apt/lists/*

WORKDIR /ros2_ws

COPY entrypoint.sh /entrypoint.sh
RUN chmod +x /entrypoint.sh

ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]

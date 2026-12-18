FROM osrf/ros:lyrical-desktop
RUN apt-get update && apt-get full-upgrade -y && apt-get install -y \
    ros-lyrical-behaviortree-cpp \
    ros-lyrical-ros2-control \
    ros-lyrical-ros2-controllers \
    libboost-dev \
    python3-matplotlib \
    && rm -rf /var/lib/apt/lists/*
RUN echo "source /opt/ros/lyrical/setup.bash" >> /root/.bashrc && \
    echo "[ -f /ros2_ws/install/setup.bash ] && source /ros2_ws/install/setup.bash" >> /root/.bashrc
WORKDIR /ros2_ws
COPY entrypoint.sh /
RUN chmod +x /entrypoint.sh
ENTRYPOINT ["/entrypoint.sh"]
CMD ["bash"]

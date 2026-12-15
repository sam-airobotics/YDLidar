#!/usr/bin/env bash
# Checks and installs dependencies for the ydlidar ROS 2 package.
# Supports ROS 2 Humble (Ubuntu 22.04) and Jazzy (Ubuntu 24.04).
#
# Usage:
#   ./scripts/install_deps.sh          # check and install missing deps
#   ./scripts/install_deps.sh --check  # check only (no install)

set -euo pipefail

CHECK_ONLY=0
if [[ "${1:-}" == "--check" ]]; then
  CHECK_ONLY=1
fi

RED='\033[0;31m'
GREEN='\033[0;32m'
YELLOW='\033[1;33m'
NC='\033[0m'

info()  { echo -e "${GREEN}[ok]${NC} $*"; }
warn()  { echo -e "${YELLOW}[missing]${NC} $*"; }
err()   { echo -e "${RED}[error]${NC} $*" >&2; }

SCRIPT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
PKG_DIR="$(cd "${SCRIPT_DIR}/.." && pwd)"

# --- Detect ROS distro ---
if [[ -z "${ROS_DISTRO:-}" ]]; then
  for d in jazzy humble; do
    if [[ -f "/opt/ros/${d}/setup.bash" ]]; then
      # shellcheck source=/dev/null
      source "/opt/ros/${d}/setup.bash"
      break
    fi
  done
fi

if [[ -z "${ROS_DISTRO:-}" ]]; then
  err "ROS 2 not found. Install ROS 2 Humble or Jazzy first:"
  err "  https://docs.ros.org/en/humble/Installation.html"
  err "  https://docs.ros.org/en/jazzy/Installation.html"
  exit 1
fi

if [[ "${ROS_DISTRO}" != "humble" && "${ROS_DISTRO}" != "jazzy" ]]; then
  err "Unsupported ROS_DISTRO='${ROS_DISTRO}'. Supported: humble, jazzy."
  exit 1
fi

info "ROS 2 distro: ${ROS_DISTRO}"

SUDO=""
if [[ "$(id -u)" -ne 0 ]]; then
  if command -v sudo >/dev/null 2>&1; then
    SUDO="sudo"
  else
    err "sudo not found and not running as root."
    exit 1
  fi
fi

APT_UPDATED=0
apt_update_once() {
  if [[ $APT_UPDATED -eq 0 ]]; then
    echo "Updating apt package index..."
    $SUDO apt-get update -qq
    APT_UPDATED=1
  fi
}

install_apt() {
  local pkgs=("$@")
  if [[ $CHECK_ONLY -eq 1 ]]; then
    warn "Would install: ${pkgs[*]}"
    return 0
  fi
  apt_update_once
  echo "Installing: ${pkgs[*]}"
  $SUDO apt-get install -y "${pkgs[@]}"
}

MISSING=0

# --- System build tools ---
declare -a SYS_PKGS=(build-essential cmake pkg-config git python3-colcon-common-extensions python3-rosdep)
declare -a MISSING_SYS=()
for pkg in "${SYS_PKGS[@]}"; do
  if dpkg -s "$pkg" >/dev/null 2>&1; then
    info "$pkg"
  else
    warn "$pkg (system package)"
    MISSING_SYS+=("$pkg")
    MISSING=1
  fi
done
if [[ ${#MISSING_SYS[@]} -gt 0 ]]; then
  install_apt "${MISSING_SYS[@]}"
fi

# --- ROS 2 package dependencies ---
# Core deps required to build/run the driver
declare -a ROS_PKGS=(
  "ros-${ROS_DISTRO}-ament-cmake"
  "ros-${ROS_DISTRO}-rclcpp"
  "ros-${ROS_DISTRO}-sensor-msgs"
  "ros-${ROS_DISTRO}-std-srvs"
  "ros-${ROS_DISTRO}-tf2-ros"
  "ros-${ROS_DISTRO}-launch"
  "ros-${ROS_DISTRO}-launch-ros"
  "ros-${ROS_DISTRO}-rviz2"
  "ros-${ROS_DISTRO}-slam-toolbox"
  "ros-${ROS_DISTRO}-cartographer-ros"
)
declare -a MISSING_ROS=()
for pkg in "${ROS_PKGS[@]}"; do
  if dpkg -s "$pkg" >/dev/null 2>&1; then
    info "$pkg"
  else
    warn "$pkg"
    MISSING_ROS+=("$pkg")
    MISSING=1
  fi
done
if [[ ${#MISSING_ROS[@]} -gt 0 ]]; then
  install_apt "${MISSING_ROS[@]}"
fi

# --- rosdep (covers package.xml deps) ---
if command -v rosdep >/dev/null 2>&1; then
  info "rosdep"
  if [[ $CHECK_ONLY -eq 0 ]]; then
    if [[ ! -f /etc/ros/rosdep/sources.list.d/20-default.list ]]; then
      echo "Initializing rosdep..."
      $SUDO rosdep init || true
    fi
    echo "Updating rosdep..."
    rosdep update --rosdistro "${ROS_DISTRO}" >/dev/null || rosdep update >/dev/null || true
    echo "Running rosdep install for ${PKG_DIR}..."
    rosdep install --from-paths "${PKG_DIR}" --ignore-src -r -y --rosdistro "${ROS_DISTRO}" || true
  fi
else
  warn "rosdep not found"
  MISSING=1
fi

# --- Serial port access ---
if id -nG "$USER" 2>/dev/null | grep -qw dialout; then
  info "user '$USER' is in dialout group (serial access)"
else
  warn "user '$USER' is not in 'dialout' group (needed for /dev/ttyUSB* access)"
  if [[ $CHECK_ONLY -eq 0 ]]; then
    echo "Adding $USER to dialout group..."
    $SUDO usermod -aG dialout "$USER" || true
    echo "  -> Log out/in (or reboot) for group change to take effect."
  else
    echo "  -> Run: sudo usermod -aG dialout $USER"
  fi
  MISSING=1
fi

echo
if [[ $CHECK_ONLY -eq 1 ]]; then
  if [[ $MISSING -eq 0 ]]; then
    echo "All dependencies are present."
  else
    echo "Some dependencies are missing (see above). Re-run without --check to install."
    exit 2
  fi
else
  echo "Dependency check/install complete for ROS 2 ${ROS_DISTRO}."
  echo "Build with:"
  echo "  source /opt/ros/${ROS_DISTRO}/setup.bash"
  echo "  colcon build --symlink-install --packages-select ydlidar"
fi

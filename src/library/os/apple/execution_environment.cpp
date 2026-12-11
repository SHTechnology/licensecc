/*
 * execution_environment.cpp (macOS 适配实现)
 *
 * macOS 上没有 /proc/self/cgroup 与 /var/run/systemd/container，
 * 容器/虚拟化判定统一降级为 NONE，具体判断由 execution_environment_common.cpp
 * 结合 cpu_info / dmi_info 完成。
 */

#include "../execution_environment.hpp"

namespace license {
namespace os {

ExecutionEnvironment::ExecutionEnvironment() : m_container_type(CONTAINER_TYPE::NONE) {}

}  // namespace os
}  // namespace license

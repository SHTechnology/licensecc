/*
 * dmi_info.cpp (macOS 适配实现)
 *
 * macOS 没有 DMI/SMBIOS，这里用 sysctl 的硬件型号信息填充，
 * 只为满足 ExecutionEnvironment 的虚拟化/云环境判断，取不到就留空。
 */

#include <sys/sysctl.h>
#include <sys/types.h>
#include <string>
#include <cstring>

#include "../../base/string_utils.h"
#include "../dmi_info.hpp"

namespace license {
namespace os {
using namespace std;

static string sysctl_string(const char *name) {
	size_t size = 0;
	if (sysctlbyname(name, nullptr, &size, nullptr, 0) != 0 || size == 0) {
		return string();
	}
	string value(size, '\0');
	if (sysctlbyname(name, &value[0], &size, nullptr, 0) != 0) {
		return string();
	}
	value.resize(strlen(value.c_str()));
	return toupper_copy(value);
}

DmiInfo::DmiInfo() {
	m_sys_vendor = sysctl_string("hw.model");
	m_bios_vendor = sysctl_string("hw.model");
	// macOS 无 BIOS 描述信息，留空即可
	m_bios_description = "";
	m_cpu_manufacturer = sysctl_string("machdep.cpu.vendor");
	m_cpu_cores = 0;
}

}  // namespace os
}  // namespace license

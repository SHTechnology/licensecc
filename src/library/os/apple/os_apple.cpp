/*
 * os_apple.cpp (macOS 适配实现)
 *
 * 对应 linux/os_linux.cpp 的 os 层能力，macOS 无 /proc、/sys、mntent，改用：
 *  - getmntinfo / statfs  获取挂载卷信息
 *  - gethostname         机器名
 *  - _NSGetExecutablePath 可执行文件路径
 *  - $HOME               用户目录
 */

#include <mach-o/dyld.h>
#include <sys/mount.h>
#include <sys/param.h>
#include <unistd.h>

#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>

#include "../../base/logger.h"
#include "../../base/string_utils.h"
#include "../os.h"

using namespace std;
using namespace license;

FUNCTION_RETURN getDiskInfos(std::vector<DiskInfo> &disk_infos) {
	struct statfs *mnts = nullptr;
	const int count = getmntinfo(&mnts, MNT_NOWAIT);
	if (count <= 0) {
		return FUNC_RET_ERROR;
	}

	disk_infos.clear();
	disk_infos.reserve(static_cast<size_t>(count));
	int id = 0;
	for (int i = 0; i < count; i++) {
		const struct statfs &fs = mnts[i];
		const string fstype(fs.f_fstypename);
		// 跳过虚拟文件系统，只保留真实存储卷
		if (fstype == "devfs" || fstype == "autofs" || fstype == "map" || fstype == "procfs") {
			continue;
		}
		const string device(fs.f_mntfromname);
		if (device.rfind("/dev/", 0) != 0) {
			continue;
		}

		DiskInfo info = {};
		info.id = id++;
		mstrlcpy(info.device, device.c_str(), sizeof(info.device) - 1);

		// macOS 取卷 UUID 需要额外调用 diskutil/IOKit，这里用 fsid 作为稳定指纹
		unsigned char sn[8] = {0};
		const unsigned int fsid = static_cast<unsigned int>(fs.f_fsid.val[0]);
		const unsigned int fsid2 = static_cast<unsigned int>(fs.f_fsid.val[1]);
		for (int k = 0; k < 4; k++) {
			sn[k] = static_cast<unsigned char>((fsid >> (k * 8)) & 0xFF);
			sn[k + 4] = static_cast<unsigned char>((fsid2 >> (k * 8)) & 0xFF);
		}
		memcpy(info.disk_sn, sn, sizeof(info.disk_sn));
		info.sn_initialized = true;

		mstrlcpy(info.label, fs.f_mntonname, sizeof(info.label) - 1);
		info.label_initialized = (info.label[0] != '\0');
		info.preferred = (string(fs.f_mntonname) == "/");

		disk_infos.push_back(info);
	}

	return disk_infos.empty() ? FUNC_RET_NOT_AVAIL : FUNC_RET_OK;
}

FUNCTION_RETURN getUserHomePath(char buffer[MAX_PATH]) {
	const char *home = getenv("HOME");
	if (home == nullptr || home[0] == '\0') {
		return FUNC_RET_NOT_AVAIL;
	}
	mstrlcpy(buffer, home, MAX_PATH - 1);
	return FUNC_RET_OK;
}

FUNCTION_RETURN getModuleName(char buffer[MAX_PATH]) {
	uint32_t size = static_cast<uint32_t>(MAX_PATH);
	if (_NSGetExecutablePath(buffer, &size) != 0) {
		return FUNC_RET_BUFFER_TOO_SMALL;
	}
	return FUNC_RET_OK;
}

FUNCTION_RETURN getMachineName(unsigned char identifier[6]) {
	char hostname[MAX_PATH] = {0};
	if (gethostname(hostname, sizeof(hostname) - 1) != 0) {
		return FUNC_RET_ERROR;
	}
	const size_t len = strlen(hostname);
	if (len < 6) {
		return FUNC_RET_NOT_AVAIL;
	}
	memcpy(identifier, hostname, 6);
	return FUNC_RET_OK;
}

FUNCTION_RETURN getOsSpecificIdentifier(unsigned char identifier[6]) {
	(void)identifier;
	return FUNC_RET_NOT_AVAIL;
}


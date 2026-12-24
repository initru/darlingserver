#include <darlingserver/utility.hpp>
#include <cerrno>
#include <fcntl.h>
#include <sys/mman.h>
#include <unistd.h>

int DarlingServer::createSharedObject(const char* name, size_t size, unsigned int seals, void** mapping) {
	int fd = memfd_create(name, MFD_CLOEXEC | MFD_ALLOW_SEALING);
	if (fd < 0) {
		return -errno;
	}
	if (ftruncate(fd, size) < 0) {
		int code = -errno;
		close(fd);
		return code;
	}
	void* map = mmap(nullptr, size, PROT_READ | PROT_WRITE, MAP_SHARED, fd, 0);
	if (map == MAP_FAILED) {
		int code = -errno;
		close(fd);
		return code;
	}
	// the server's mapping exists before F_SEAL_FUTURE_WRITE, so it stays writable while a process's can't be
	if (fcntl(fd, F_ADD_SEALS, seals) < 0) {
		int code = -errno;
		munmap(map, size);
		close(fd);
		return code;
	}
	*mapping = map;
	return fd;
};

DarlingServer::FD::FD():
	_fd(-1)
	{};

DarlingServer::FD::FD(int fd):
	_fd(fd)
	{};

DarlingServer::FD::~FD() {
	if (_fd != -1) {
		close(_fd);
	}
};

DarlingServer::FD::FD(FD&& other):
	_fd(other._fd)
{
	other._fd = -1;
};

DarlingServer::FD& DarlingServer::FD::operator=(FD&& other) {
	if (_fd != -1) {
		close(_fd);
	}
	_fd = other._fd;
	other._fd = -1;
	return *this;
};

int DarlingServer::FD::fd() const {
	return _fd;
};

int DarlingServer::FD::extract() {
	auto fd = _fd;
	_fd = -1;
	return fd;
};

DarlingServer::FD::operator bool() {
	return _fd != -1;
};

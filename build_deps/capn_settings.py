import multiprocessing
import os
import shutil
import subprocess

from component_configurator import Configurator


class CapnSettings(Configurator):
    def __init__(self, settings):
        Configurator.__init__(self, settings)
        self._version = '1.6.1'
        self._package_name = 'capnproto'
        self._script_revision = '0'

        self._package_url = 'https://github.com//capnproto/' + self._package_name + '/archive/refs/tags/v%s.zip' % self._version

    def get_package_name(self):
        return self._package_name + '-' + self._version

    def get_revision_string(self):
        return self._version + '-' + self._script_revision

    def get_install_dir(self):
        return os.path.join(self._project_settings.get_common_build_dir(), 'capn')

    def get_url(self):
        return self._package_url

    def is_archive(self):
        return True

    def config(self):
        command = ['cmake', self.get_unpacked_sources_dir() ]

        # for static lib
        if self._project_settings.on_windows() and self._project_settings.get_link_mode() != 'shared':
            if self._project_settings.get_build_mode() == 'debug':
                command.append('"-DCMAKE_C_FLAGS_DEBUG=/D_DEBUG /MTd /Zi /Ob0 /Od /RTC1"')
                command.append('"-DCMAKE_CXX_FLAGS_DEBUG=/D_DEBUG /MTd /Zi /Ob0 /Od /RTC1"')
            else:
                command.append('"-DCMAKE_C_FLAGS_RELEASE=/MT /O2 /Ob2 /D NDEBUG"')
                command.append('"-DCMAKE_CXX_FLAGS_RELEASE=/MT /O2 /Ob2 /D NDEBUG"')
                command.append('"-DCMAKE_C_FLAGS_RELWITHDEBINFO=/MT /O2 /Ob2 /D NDEBUG"')
                command.append('"-DCMAKE_CXX_FLAGS_RELWITHDEBINFO=/MT /O2 /Ob2 /D NDEBUG"')

        command.append('-G')
        command.append(self._project_settings.get_cmake_generator())
        if self._project_settings.on_windows():
            command.append('-A x64')

        print(command)
        if self._project_settings.on_windows():
            cmdStr = r' '.join(command)
            result = subprocess.call(cmdStr)
        else:
            result = subprocess.call(command)
        
        return result == 0

    def make_windows(self):
        command1 = ['msbuild',
                   self.get_solution_file(),
                   '/t:capnp_tool',
                   '/p:Configuration=' + self.get_win_build_configuration(),
                   '/p:CL_MPCount=' + str(max(1, multiprocessing.cpu_count() - 1))
                  ]
        result1 = subprocess.call(command1)

        command2 = ['msbuild',
                   self.get_solution_file(),
                   '/t:capnpc_cpp',
                   '/p:Configuration=' + self.get_win_build_configuration(),
                   '/p:CL_MPCount=' + str(max(1, multiprocessing.cpu_count() - 1))
                  ]
        result2 = subprocess.call(command2)
        return (result1 == 0) and (result2 == 0)

    def get_solution_file(self):
        return "Cap'n Proto Root.sln"

    def get_win_build_configuration(self):
        if self._project_settings.get_build_mode() == 'release':
            return 'RelWithDebInfo'
        else:
            return 'Debug'

    def install_headers(self):
        include_capnp_dir = os.path.join(self.get_unpacked_sources_dir(), 'c++', 'src', 'capnp')
        include_kj_dir = os.path.join(self.get_unpacked_sources_dir(), 'c++', 'src', 'kj')
        install_include_capnp_dir = os.path.join(self.get_install_dir(), 'include', 'capnp')
        install_include_kj_dir = os.path.join(self.get_install_dir(), 'include', 'kj')
        install_import_dir = os.path.join(self.get_install_dir(), 'import', 'capnp')

        self.filter_copy(include_capnp_dir, install_include_capnp_dir, '.h')
        self.filter_copy(include_kj_dir, install_include_kj_dir, '.h')
        self.filter_copy(include_capnp_dir, install_import_dir, '.capnp')

        return True

    def install_win(self):
        lib_dir = os.path.join(self.get_build_dir(), "c++", "src", "capnp", self.get_win_build_configuration())
        kj_dir = os.path.join(self.get_build_dir(), "c++", "src", "kj", self.get_win_build_configuration())
        install_bin_dir = os.path.join(self.get_install_dir(), 'bin')
        install_lib_dir = os.path.join(self.get_install_dir(), 'lib')

        self.filter_copy(lib_dir, install_bin_dir, '.exe')
        self.filter_copy(lib_dir, install_lib_dir, '.lib')
        self.filter_copy(kj_dir, install_lib_dir, '.lib', False)

        return self.install_headers()

    def make_x(self):
        command = ['make', '-j', str(multiprocessing.cpu_count())]

        result = subprocess.call(command)
        return result == 0

    def install_x(self):
        lib_dir = os.path.join(self.get_build_dir(), "c++", "src", "capnp")
        kj_lib_dir = os.path.join(self.get_build_dir(), "c++", "src", "kj")
        install_bin_dir = os.path.join(self.get_install_dir(), 'bin')
        install_lib_dir = os.path.join(self.get_install_dir(), 'lib')

        self.filter_copy(lib_dir, install_lib_dir, '.a')
        self.filter_copy(kj_lib_dir, install_lib_dir, '.a', False)
        self.filter_copy(lib_dir, install_bin_dir, 'capnpc-c++')
        self.filter_copy(lib_dir, install_bin_dir, 'capnp', False)

        return self.install_headers()

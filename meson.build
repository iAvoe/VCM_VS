project('vcm', 'cpp',
  default_options : ['buildtype=release', 'b_ndebug=if-release', 'cpp_std=c++17'],
  meson_version : '>=0.63.0',
  version : '2.0.0'
)

# VapourSynth API 4 plugin exporting VapourSynthPluginInit2.
# Bundled VapourSynth4.h / VSHelper4.h mean no link-time dependency on
# libvapoursynth. libfftw3f is statically linked by default (static_fftw=true),
# or dynamically loaded at runtime if -Dstatic_fftw=false.
incs = include_directories('vapoursynth', 'src')

cxx = meson.get_compiler('cpp')
cpu = host_machine.cpu_family()
msvc = cxx.get_argument_syntax() == 'msvc'

# Strict IEEE float math so scalar and every SIMD level agree bit-for-bit.
if msvc
  add_project_arguments('/fp:precise', language : 'cpp')
else
  add_project_arguments('-Wall', '-ffp-contract=off', language : 'cpp')
endif

# Separate static library per ISA level for safe runtime CPU dispatch.
simd_libs = []

if cpu == 'x86_64' or cpu == 'x86'
  simd_libs += static_library('vcm_avx', 'src/vcm_x86_avx.cpp',
    include_directories : incs,
    cpp_args : msvc ? ['/arch:AVX'] : ['-mavx', '-mssse3'],
    gnu_symbol_visibility : 'hidden')
  simd_libs += static_library('vcm_avx2', 'src/vcm_x86_avx2.cpp',
    include_directories : incs,
    cpp_args : msvc ? ['/arch:AVX2'] : ['-mavx2'],
    gnu_symbol_visibility : 'hidden')
elif cpu == 'aarch64'
  simd_libs += static_library('vcm_neon', 'src/vcm_neon.cpp',
    include_directories : incs,
    gnu_symbol_visibility : 'hidden')
endif

# Stable scalar references are also used for SIMD tails and NaN groups.
scalar_cpp_args = ['-fno-tree-vectorize']
if cxx.get_id() == 'msvc'
  scalar_cpp_args = ['/Qvec-']
elif msvc
  scalar_cpp_args = ['/clang:-fno-vectorize', '/clang:-fno-slp-vectorize']
elif cxx.get_id() == 'clang'
  scalar_cpp_args = ['-fno-vectorize', '-fno-slp-vectorize']
endif

core = static_library('vcm_core', 'src/vcm_simd.cpp',
  include_directories : incs,
  cpp_args : scalar_cpp_args,
  link_with : simd_libs,
  gnu_symbol_visibility : 'hidden')

deps = []
plugin_cpp_args = []
extra_incs = []

if get_option('static_fftw')
  fftw_dir = get_option('fftw_dir')
  fftw_dep = disabler()
  if fftw_dir != ''
    fftw_lib = cxx.find_library('fftw3f',
      dirs : [join_paths(fftw_dir, 'lib'), join_paths(fftw_dir, 'lib64')],
      static : true,
      required : true)
    fftw_dep = declare_dependency(
      dependencies : fftw_lib,
      include_directories : include_directories(join_paths(fftw_dir, 'include')))
  else
    fftw_dep = dependency('fftw3f', static : true, required : false)
    if not fftw_dep.found()
      # Fall back to non-static pkg-config lookup if distro lacks static pc flag,
      # or static library search on standard paths.
      fftw_dep = dependency('fftw3f', required : true)
    endif
  endif
  deps += fftw_dep
  plugin_cpp_args += ['-DVCM_STATIC_FFTW']
  if not msvc and host_machine.system() != 'windows'
    deps += cxx.find_library('m', required : false)
  endif
else
  if not msvc and host_machine.system() != 'windows'
    deps += cxx.find_library('dl', required : false)
  endif
endif

# VapourSynth only autoloads *.dylib on macOS.
module_kwargs = {}
if host_machine.system() == 'darwin'
  module_kwargs += {'name_suffix' : 'dylib'}
endif

if get_option('python_package')
  # Autoload directory used by the VapourSynth PyPI package.
  py = import('python').find_installation(pure : false)
  install_dir = join_paths(py.get_install_dir(), 'vapoursynth', 'plugins')
else
  install_dir = join_paths(get_option('prefix'), get_option('libdir'), 'vapoursynth')
endif

shared_module('vcm', 'src/vcm.cpp',
  include_directories : incs,
  cpp_args : plugin_cpp_args,
  link_with : core,
  dependencies : deps,
  name_prefix : '',
  install : true,
  install_dir : install_dir,
  gnu_symbol_visibility : 'hidden',
  kwargs : module_kwargs
)

# Host-independent kernel verification: scalar vs every SIMD level supported.
test_core = executable('test_kernels', 'test/test_kernels.cpp',
  include_directories : incs,
  link_with : core)
test('kernels', test_core)

test_helpers = executable('test_helpers', 'test/test_helpers.cpp',
  include_directories : incs,
  link_with : core)
test('helpers', test_helpers)

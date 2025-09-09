project(
  'arduino_rpc',
  'cpp',
  version : '0.1',
  meson_version : '>= 1.3.0',
  default_options : ['warning_level=3', 'cpp_std=c++20'],
)

dependencies = [
  dependency('fmt'),
  dependency('asio')
]

src= [
'arduino_rpc.cpp', 'fux/lib/rpc/rpc.cpp'
]
header = [
  'fux/lib/rpc'
]

exe = executable(
  'arduino_rpc',
  src,
  install : true,
  include_directories: header,
  dependencies : dependencies,
)

test('basic', exe)

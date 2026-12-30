apps += Lab::App
app_headers += apps/lab/app.h

app_lab_test_src = $(addprefix apps/lab/,\
  catalog.cpp \
  formula.cpp \
  painter.cpp \
  parametric_surface.cpp \
  text.cpp \
  tool.cpp \
  tools/calculus.cpp \
  tools/dynamics.cpp \
  tools/geometry.cpp \
  tools/topology.cpp \
)

app_lab_src = $(addprefix apps/lab/,\
  app.cpp \
  menu_controller.cpp \
  scene_controller.cpp \
  settings_controller.cpp \
)

app_lab_src += $(app_lab_test_src)
apps_src += $(app_lab_src)

i18n_files += $(call i18n_with_universal_for,lab/base)

tests_src += $(addprefix apps/lab/test/,\
  formula.cpp \
  tools.cpp \
)

$(eval $(call depends_on_image,apps/lab/app.cpp,apps/lab/lab_icon.png))

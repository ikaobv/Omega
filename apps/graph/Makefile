apps += Graph::App
app_headers += apps/graph/app.h

app_graph_test_src = $(addprefix apps/graph/,\
  continuous_function_store.cpp \
)

app_graph_src = $(addprefix apps/graph/,\
  app.cpp \
  graph/banner_view.cpp \
  graph/calculation_graph_controller.cpp \
  graph/calculation_parameter_controller.cpp \
  graph/curve_parameter_controller.cpp \
  graph/extremum_graph_controller.cpp \
  graph/graph_controller.cpp \
  graph/graph_controller_helper.cpp \
  graph/graph_view.cpp \
  graph/preimage_graph_controller.cpp\
  graph/preimage_parameter_controller.cpp\
  graph/integral_graph_controller.cpp \
  graph/intersection_graph_controller.cpp \
  graph/root_graph_controller.cpp \
  graph/tangent_graph_controller.cpp \
  list/domain_parameter_controller.cpp \
  list/list_controller.cpp \
  list/list_parameter_controller.cpp \
  list/text_field_function_title_cell.cpp \
  list/type_helper.cpp \
  list/type_parameter_controller.cpp \
  values/abscissa_title_cell.cpp \
  values/derivative_parameter_controller.cpp \
  values/function_parameter_controller.cpp \
  values/interval_parameter_selector_controller.cpp \
  values/values_controller.cpp \
)

# See apps/graph/list/type_helper.h
ifeq ($(PLATFORM),simulator)
SFLAGS += -DGRAPH_SURFACES=1
app_graph_test_src += $(addprefix apps/graph/surface/,\
  equation_mesh.cpp \
  surface_function.cpp \
  surface_mesh.cpp \
  surface_renderer.cpp \
)
app_graph_test_src += apps/graph/list/equation_library.cpp
app_graph_src += apps/graph/list/equation_library_controller.cpp
app_graph_src += $(addprefix apps/graph/surface/,\
  scene_controller.cpp \
  scene_view.cpp \
  surface_controller.cpp \
  surface_view.cpp \
)
tests_src += apps/graph/test/surface.cpp
endif

app_graph_src += $(app_graph_test_src)
apps_src += $(app_graph_src)

i18n_files += $(call i18n_without_universal_for,graph/base)

tests_src += $(addprefix apps/graph/test/,\
  caching.cpp \
  helper.cpp \
  ranges.cpp \
)

$(eval $(call depends_on_image,apps/graph/app.cpp,apps/graph/graph_icon.png))

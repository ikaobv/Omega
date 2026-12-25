#include "equation_mesh.h"
#include "surface_mesh.h"
#include <poincare/expression.h>
#include <algorithm>
#include <assert.h>
#include <cmath>

namespace Graph {

constexpr int EquationMesh::k_unit;

/* The number of tiles per side of the cube. There are fewer of them when the
 * function takes long to evaluate. */
static constexpr int k_maxNumberOfTiles = 32;
static constexpr int k_numberOfTilesWhenSlow = 20;
static constexpr int k_maxNumberOfPoints = k_maxNumberOfTiles + 1;
static constexpr int k_numberOfLines = 8;

/* Working buffers, too large for the stack. Indexes are z, y and x. */
static float sValues[k_maxNumberOfPoints][k_maxNumberOfPoints][k_maxNumberOfPoints];
/* Where the surface goes through the edge that starts at a point and follows an
 * axis, as a fraction of the length of the edge. */
static constexpr uint8_t k_noCrossing = 255;
static constexpr float k_crossingScale = 254.0f;
static uint8_t sCrossings[3][k_maxNumberOfPoints][k_maxNumberOfPoints][k_maxNumberOfPoints];
static constexpr uint16_t k_noVertex = UINT16_MAX;
static uint16_t sVertexOfCell[k_maxNumberOfTiles][k_maxNumberOfTiles][k_maxNumberOfTiles];
struct Normal {
  float x;
  float y;
  float z;
};
static Normal sNormals[EquationMesh::k_maxNumberOfVertices];

static bool isPositive(float value) {
  return value >= 0.0f;
}

/* Look for the point where the function is null between p, where its value is a,
 * and p + step on the given axis, where its value is b. */
static uint8_t crossing(SurfaceFunction * f, const float * p, int axis, float step, float a, float b) {
  if (!std::isfinite(a) || !std::isfinite(b) || isPositive(a) == isPositive(b)) {
    return k_noCrossing;
  }
  float q[3] = {p[0], p[1], p[2]};
  float t = a / (a - b);
  q[axis] = p[axis] + t * step;
  float c = f->evaluate(q[0], q[1], q[2]);
  float maxValue = std::max(std::fabs(a), std::fabs(b));
  bool sameSignAsA = isPositive(c) == isPositive(a);
  if (std::fabs(c) <= std::fabs(sameSignAsA ? a : b) + 1e-6f * maxValue) {
    // The function looks monotonous. Improve the linear interpolation.
    if (sameSignAsA && c != b) {
      t += (1.0f - t) * c / (c - b);
    } else if (!sameSignAsA && c != a) {
      t *= a / (a - c);
    }
  } else {
    /* Either the function is not monotonous, or it has a pole such as x=0 in
     * 1/x=y. In the latter case, the closer to the change of sign, the greater
     * the values. */
    float low = 0.0f;
    float high = 1.0f;
    constexpr int k_numberOfSteps = 10;
    for (int i = 0; i < k_numberOfSteps; i++) {
      t = 0.5f * (low + high);
      q[axis] = p[axis] + t * step;
      c = f->evaluate(q[0], q[1], q[2]);
      if (!std::isfinite(c)) {
        return k_noCrossing;
      }
      if (isPositive(c) == isPositive(a)) {
        low = t;
        a = c;
      } else {
        high = t;
        b = c;
      }
    }
    if (std::max(std::fabs(a), std::fabs(b)) > maxValue) {
      return k_noCrossing;
    }
  }
  return static_cast<uint8_t>(std::round(k_crossingScale * std::max(0.0f, std::min(1.0f, t))));
}

void EquationMesh::clear() {
  m_numberOfVertices = 0;
  m_numberOfQuadrilaterals = 0;
  m_numberOfSegments = 0;
}

static int16_t coordinate(float position, int numberOfTiles) {
  // position is in tiles
  return static_cast<int16_t>(std::round(EquationMesh::k_unit * (2.0f * position / numberOfTiles - 1.0f)));
}

static EquationMesh::Vertex vertexAt(const float * position, int numberOfTiles) {
  return {coordinate(position[0], numberOfTiles), coordinate(position[1], numberOfTiles), coordinate(position[2], numberOfTiles)};
}

void EquationMesh::append(SurfaceFunction * f, float halfWidth, KDColor baseColor) {
  static_assert(k_maxNumberOfPoints <= SurfaceFunction::k_maxRowLength, "SurfaceFunction cannot evaluate a whole row");
  const int tiles = f->isFast() ? k_maxNumberOfTiles : k_numberOfTilesWhenSlow;
  const int points = tiles + 1;
  const float step = 2.0f * halfWidth / tiles;

  // Step 1: Sample the function
  bool interrupted = false;
  for (int k = 0; k < points; k++) {
    interrupted = interrupted || Poincare::Expression::ShouldStopProcessing();
    for (int j = 0; j < points; j++) {
      if (interrupted) {
        std::fill(sValues[k][j], sValues[k][j] + points, NAN);
      } else {
        f->evaluateRow(-halfWidth, step, -halfWidth + j * step, -halfWidth + k * step, sValues[k][j], points);
      }
    }
  }

  // Step 2: Look for the edges the surface goes through
  for (int k = 0; k < points; k++) {
    for (int j = 0; j < points; j++) {
      for (int i = 0; i < points; i++) {
        float p[3] = {-halfWidth + i * step, -halfWidth + j * step, -halfWidth + k * step};
        float value = sValues[k][j][i];
        sCrossings[0][k][j][i] = i < tiles ? crossing(f, p, 0, step, value, sValues[k][j][i + 1]) : k_noCrossing;
        sCrossings[1][k][j][i] = j < tiles ? crossing(f, p, 1, step, value, sValues[k][j + 1][i]) : k_noCrossing;
        sCrossings[2][k][j][i] = k < tiles ? crossing(f, p, 2, step, value, sValues[k + 1][j][i]) : k_noCrossing;
      }
    }
  }

  // Step 3: Put a vertex in the middle of the crossings of each cell
  const int firstVertex = m_numberOfVertices;
  float outwards = 0.0f;
  for (int k = 0; k < tiles; k++) {
    for (int j = 0; j < tiles; j++) {
      for (int i = 0; i < tiles; i++) {
        sVertexOfCell[k][j][i] = k_noVertex;
        const int cell[3] = {i, j, k};
        /* On the sides of the cube, only consider the crossings that are on the
         * sides, so that the surface goes up to there. The first index is the
         * number of sides. */
        float sum[3][3] = {};
        int numberOfCrossings[3] = {};
        for (int axis = 0; axis < 3; axis++) {
          const int axis1 = (axis + 1) % 3;
          const int axis2 = (axis + 2) % 3;
          for (int corner = 0; corner < 4; corner++) {
            int start[3] = {i, j, k};
            start[axis1] += corner & 1;
            start[axis2] += corner >> 1;
            uint8_t t = sCrossings[axis][start[2]][start[1]][start[0]];
            if (t == k_noCrossing) {
              continue;
            }
            int sides = (start[axis1] == 0 || start[axis1] == tiles) + (start[axis2] == 0 || start[axis2] == tiles);
            for (int c = 0; c < 3; c++) {
              sum[sides][c] += start[c] + (c == axis ? t / k_crossingScale : 0.0f);
            }
            numberOfCrossings[sides]++;
          }
        }
        int sides = numberOfCrossings[2] > 0 ? 2 : (numberOfCrossings[1] > 0 ? 1 : 0);
        if (numberOfCrossings[sides] == 0) {
          continue;
        }
        // The normal is the gradient of the function
        Normal normal = {0.0f, 0.0f, 0.0f};
        for (int corner = 0; corner < 8; corner++) {
          int di = corner & 1;
          int dj = (corner >> 1) & 1;
          int dk = corner >> 2;
          float value = sValues[k + dk][j + dj][i + di];
          normal.x += di ? value : -value;
          normal.y += dj ? value : -value;
          normal.z += dk ? value : -value;
        }
        float norm = std::sqrt(normal.x * normal.x + normal.y * normal.y + normal.z * normal.z);
        if (!std::isfinite(norm)) {
          // One of the corners is undefined
          continue;
        }
        if (norm > 0.0f) {
          normal = {normal.x / norm, normal.y / norm, normal.z / norm};
        }
        if (m_numberOfVertices == k_maxNumberOfVertices) {
          continue;
        }
        float position[3];
        for (int c = 0; c < 3; c++) {
          position[c] = sum[sides][c] / numberOfCrossings[sides];
          assert(position[c] >= cell[c] && position[c] <= cell[c] + 1);
        }
        (void) cell; // Silence compilation warning about unused variable.
        const float center = 0.5f * tiles;
        outwards += normal.x * (position[0] - center) + normal.y * (position[1] - center) + normal.z * (position[2] - center);
        sNormals[m_numberOfVertices] = normal;
        m_vertices[m_numberOfVertices] = vertexAt(position, tiles);
        sVertexOfCell[k][j][i] = m_numberOfVertices++;
      }
    }
  }
  /* Both f=0 and -f=0 define the same surface, and must have the same colors.
   * Light it as if its normals were directed towards the outside. */
  if (outwards < 0.0f) {
    for (int v = firstVertex; v < m_numberOfVertices; v++) {
      sNormals[v] = {-sNormals[v].x, -sNormals[v].y, -sNormals[v].z};
    }
  }

  // Step 4: Join the vertices of the four cells around each crossing
  for (int axis = 0; axis < 3; axis++) {
    const int axis1 = (axis + 1) % 3;
    const int axis2 = (axis + 2) % 3;
    int start[3];
    for (start[2] = 0; start[2] < points; start[2]++) {
      for (start[1] = 0; start[1] < points; start[1]++) {
        for (start[0] = 0; start[0] < points; start[0]++) {
          if (sCrossings[axis][start[2]][start[1]][start[0]] == k_noCrossing || start[axis1] == 0 || start[axis1] == tiles || start[axis2] == 0 || start[axis2] == tiles) {
            continue;
          }
          constexpr int offsets[4][2] = {{0, 0}, {1, 0}, {1, 1}, {0, 1}};
          Quadrilateral quadrilateral;
          bool isComplete = m_numberOfQuadrilaterals < k_maxNumberOfQuadrilaterals;
          float height = 0.0f;
          Normal normal = {0.0f, 0.0f, 0.0f};
          for (int corner = 0; corner < 4 && isComplete; corner++) {
            int cell[3] = {start[0], start[1], start[2]};
            cell[axis1] -= offsets[corner][0];
            cell[axis2] -= offsets[corner][1];
            uint16_t vertex = sVertexOfCell[cell[2]][cell[1]][cell[0]];
            if (vertex == k_noVertex) {
              isComplete = false;
              break;
            }
            quadrilateral.vertices[corner] = vertex;
            height += m_vertices[vertex].z;
            normal.x += sNormals[vertex].x;
            normal.y += sNormals[vertex].y;
            normal.z += sNormals[vertex].z;
          }
          if (!isComplete) {
            continue;
          }
          quadrilateral.color = SurfaceMesh::TileColor(baseColor, 0.5f + 0.125f * height / k_unit, normal.x, normal.y, normal.z);
          m_quadrilaterals[m_numberOfQuadrilaterals++] = quadrilateral;
        }
      }
    }
  }

  // Step 5: Draw lines on the surface
  addSegments(tiles, SurfaceMesh::LineColor(baseColor));
}

void EquationMesh::addSegments(int tiles, KDColor color) {
  /* The lines are the intersection of the surface with planes that are
   * perpendicular to the axes. */
  for (int axis = 0; axis < 3; axis++) {
    const int axis1 = (axis + 1) % 3;
    const int axis2 = (axis + 2) % 3;
    for (int line = 0; line <= k_numberOfLines; line++) {
      int corner[3];
      corner[axis] = line * tiles / k_numberOfLines;
      for (corner[axis1] = 0; corner[axis1] < tiles; corner[axis1]++) {
        for (corner[axis2] = 0; corner[axis2] < tiles; corner[axis2]++) {
          // Look for crossings on the four sides of the tile
          Vertex ends[4];
          int numberOfEnds = 0;
          for (int side = 0; side < 4; side++) {
            int along = side < 2 ? axis1 : axis2;
            int across = side < 2 ? axis2 : axis1;
            int start[3] = {corner[0], corner[1], corner[2]};
            start[across] += side & 1;
            uint8_t t = sCrossings[along][start[2]][start[1]][start[0]];
            if (t != k_noCrossing) {
              float position[3] = {static_cast<float>(start[0]), static_cast<float>(start[1]), static_cast<float>(start[2])};
              position[along] += t / k_crossingScale;
              ends[numberOfEnds++] = vertexAt(position, tiles);
            }
          }
          for (int i = 0; i + 1 < numberOfEnds; i += 2) {
            if (m_numberOfSegments == k_maxNumberOfSegments) {
              return;
            }
            m_segments[m_numberOfSegments++] = {ends[i], ends[i + 1], color};
          }
        }
      }
    }
  }
}

/* Return the greatest coordinate of the surface relatively to the half width,
 * 0 if there is no surface in the cube, or 2 if it goes through its sides. */

static float extent(SurfaceFunction * f, float halfWidth) {
  const int tiles = f->isFast() ? 12 : 8;
  const int points = tiles + 1;
  const float step = 2.0f * halfWidth / tiles;
  float result = 0.0f;
  for (int k = 0; k < points; k++) {
    if (Poincare::Expression::ShouldStopProcessing()) {
      break;
    }
    for (int j = 0; j < points; j++) {
      f->evaluateRow(-halfWidth, step, -halfWidth + j * step, -halfWidth + k * step, sValues[k][j], points);
      for (int i = 0; i < points; i++) {
        float value = sValues[k][j][i];
        if (!std::isfinite(value)) {
          continue;
        }
        const float previousValues[3] = {i > 0 ? sValues[k][j][i - 1] : NAN, j > 0 ? sValues[k][j - 1][i] : NAN, k > 0 ? sValues[k - 1][j][i] : NAN};
        const int index[3] = {i, j, k};
        for (int axis = 0; axis < 3; axis++) {
          if (!std::isfinite(previousValues[axis]) || isPositive(previousValues[axis]) == isPositive(value)) {
            continue;
          }
          for (int c = 0; c < 3; c++) {
            if (c != axis && (index[c] == 0 || index[c] == tiles)) {
              return 2.0f;
            }
            float a = std::fabs(2.0f * index[c] / tiles - 1.0f);
            float b = c == axis ? std::fabs(2.0f * (index[c] - 1) / tiles - 1.0f) : a;
            result = std::max(result, std::max(a, b));
          }
        }
      }
    }
  }
  return result;
}

float EquationMesh::InterestingHalfWidth(SurfaceFunction * f) {
  constexpr float k_halfWidths[] = {0.1f, 0.2f, 0.5f, 1.0f, 2.0f, 5.0f, 10.0f, 20.0f, 50.0f, 100.0f, 200.0f, 500.0f, 1000.0f};
  constexpr int k_numberOfHalfWidths = sizeof(k_halfWidths) / sizeof(float);
  constexpr int k_default = 5;
  /* A surface that is not bounded by a cube this wide is likely not to be
   * bounded at all. */
  constexpr int k_lastWhenUnbounded = 7;
  int firstNotEmpty = -1;
  for (int i = k_default; i < k_numberOfHalfWidths && !(firstNotEmpty >= 0 && i > k_lastWhenUnbounded); i++) {
    float e = extent(f, k_halfWidths[i]);
    if (e == 0.0f) {
      continue;
    }
    if (e > 1.0f) {
      firstNotEmpty = firstNotEmpty < 0 ? i : firstNotEmpty;
      continue;
    }
    // The whole surface is visible. Zoom in as long as it is.
    while (i > 0 && e > 0.0f && e * k_halfWidths[i] <= 0.9f * k_halfWidths[i - 1]) {
      i--;
      e = extent(f, k_halfWidths[i]);
    }
    return k_halfWidths[i];
  }
  for (int i = k_default - 1; i >= 0 && firstNotEmpty < 0; i--) {
    // The surface may be small enough to hide between the points
    if (extent(f, k_halfWidths[i]) > 0.0f) {
      firstNotEmpty = i;
    }
  }
  return k_halfWidths[firstNotEmpty < 0 ? k_default : firstNotEmpty];
}

}

#pragma once

// Small geodesy helpers shared by the decoder, recovery navigation and
// prediction code. Angles are in degrees unless the name says otherwise.
namespace GeoMath {

double degToRad(double degrees);
double radToDeg(double radians);

bool isValidLatLon(double latitude, double longitude);

// Great-circle distance on a spherical Earth.
double distanceMetres(double lat1, double lon1, double lat2, double lon2);

// Initial bearing from point 1 to point 2, 0..360 true.
double bearingDegrees(double lat1, double lon1, double lat2, double lon2);

// WGS84 ECEF position to latitude/longitude/altitude. Outputs NAN for the
// Earth's centre, which is what an empty RS41 GPS block decodes to.
void ecefToGeodetic(
    double x, double y, double z,
    double& latitude, double& longitude, double& altitudeMetres
);

// ECEF velocity to ground speed, heading and climb rate at a given position.
void ecefVelocityToLocal(
    double vx, double vy, double vz,
    double latitude, double longitude,
    double& horizontalSpeed, double& headingDegrees, double& verticalSpeed
);

}

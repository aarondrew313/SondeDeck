#include "geo_math.h"

#include <math.h>

namespace GeoMath {
namespace {
constexpr double PI_D = 3.14159265358979323846;
constexpr double EARTH_RADIUS_M = 6371000.0;

// WGS84 ellipsoid.
constexpr double WGS84_A = 6378137.0;
constexpr double WGS84_B = 6356752.31424518;

double normaliseBearing(double degrees) {
    while (degrees < 0.0) {
        degrees += 360.0;
    }
    while (degrees >= 360.0) {
        degrees -= 360.0;
    }
    return degrees;
}
}

double degToRad(double degrees) {
    return degrees * PI_D / 180.0;
}

double radToDeg(double radians) {
    return radians * 180.0 / PI_D;
}

bool isValidLatLon(double latitude, double longitude) {
    return isfinite(latitude) && isfinite(longitude) &&
           latitude >= -90.0 && latitude <= 90.0 &&
           longitude >= -180.0 && longitude <= 180.0;
}

double distanceMetres(double lat1, double lon1, double lat2, double lon2) {
    const double phi1 = degToRad(lat1);
    const double phi2 = degToRad(lat2);
    const double sinHalfDPhi = sin(degToRad(lat2 - lat1) / 2.0);
    const double sinHalfDLambda = sin(degToRad(lon2 - lon1) / 2.0);

    const double a = sinHalfDPhi * sinHalfDPhi +
                     cos(phi1) * cos(phi2) * sinHalfDLambda * sinHalfDLambda;

    return EARTH_RADIUS_M * 2.0 * atan2(sqrt(a), sqrt(1.0 - a));
}

double bearingDegrees(double lat1, double lon1, double lat2, double lon2) {
    const double phi1 = degToRad(lat1);
    const double phi2 = degToRad(lat2);
    const double dLambda = degToRad(lon2 - lon1);

    const double y = sin(dLambda) * cos(phi2);
    const double x = cos(phi1) * sin(phi2) - sin(phi1) * cos(phi2) * cos(dLambda);

    return normaliseBearing(radToDeg(atan2(y, x)));
}

void ecefToGeodetic(
    double x, double y, double z,
    double& latitude, double& longitude, double& altitudeMetres
) {
    constexpr double a = WGS84_A;
    constexpr double b = WGS84_B;
    constexpr double e2 = (a * a - b * b) / (a * a);
    constexpr double ee2 = (a * a - b * b) / (b * b);

    const double p = sqrt(x * x + y * y);

    if (p < 1e-6 && fabs(z) < 1e-6) {
        latitude = NAN;
        longitude = NAN;
        altitudeMetres = NAN;
        return;
    }

    // Bowring's closed-form approximation.
    const double theta = atan2(z * a, p * b);
    const double sinTheta = sin(theta);
    const double cosTheta = cos(theta);

    const double phi = atan2(
        z + ee2 * b * sinTheta * sinTheta * sinTheta,
        p - e2 * a * cosTheta * cosTheta * cosTheta
    );

    const double sinPhi = sin(phi);
    const double radius = a / sqrt(1.0 - e2 * sinPhi * sinPhi);

    altitudeMetres = p / cos(phi) - radius;
    latitude = radToDeg(phi);
    longitude = radToDeg(atan2(y, x));
}

void ecefVelocityToLocal(
    double vx, double vy, double vz,
    double latitude, double longitude,
    double& horizontalSpeed, double& headingDegrees, double& verticalSpeed
) {
    const double sinLat = sin(degToRad(latitude));
    const double cosLat = cos(degToRad(latitude));
    const double sinLon = sin(degToRad(longitude));
    const double cosLon = cos(degToRad(longitude));

    const double north = -vx * sinLat * cosLon - vy * sinLat * sinLon + vz * cosLat;
    const double east  = -vx * sinLon + vy * cosLon;
    const double up    =  vx * cosLat * cosLon + vy * cosLat * sinLon + vz * sinLat;

    horizontalSpeed = sqrt(north * north + east * east);
    verticalSpeed = up;

    headingDegrees = radToDeg(atan2(east, north));
    if (headingDegrees < 0.0) {
        headingDegrees += 360.0;
    }
}

}

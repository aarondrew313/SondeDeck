#include "recovery_navigation.h"

#include <math.h>

#include "geo_math.h"

NavigationInfo calculateNavigation(LocalGps& localGps, const SondeState& sonde) {
    NavigationInfo info;
    const SondeTelemetry& target = sonde.telemetry;

    info.localFixValid = localGps.fixValid();
    info.sondeFixValid = sonde.gpsUsable;

    info.localLatitude = localGps.latitude();
    info.localLongitude = localGps.longitude();
    info.localAltitudeMetres = localGps.altitudeMetres();
    info.localSatellites = localGps.satellites();
    info.localHdop = localGps.hdop();
    info.localFixAgeMs = localGps.fixAgeMs();

    if (!info.localFixValid || !info.sondeFixValid ||
        !isfinite(info.localLatitude) || !isfinite(info.localLongitude) ||
        !isfinite(target.latitude) || !isfinite(target.longitude)) {
        return info;
    }

    info.distanceMetres = GeoMath::distanceMetres(
        info.localLatitude, info.localLongitude, target.latitude, target.longitude);
    info.bearingDegrees = GeoMath::bearingDegrees(
        info.localLatitude, info.localLongitude, target.latitude, target.longitude);

    // Missing altitudes count as level with each other.
    const double localAltitude =
        isfinite(info.localAltitudeMetres) ? info.localAltitudeMetres : 0.0;
    const double sondeAltitude =
        isfinite(target.altitudeMetres) ? target.altitudeMetres : localAltitude;

    info.relativeAltitudeMetres = sondeAltitude - localAltitude;
    info.straightLineMetres = sqrt(
        info.distanceMetres * info.distanceMetres +
        info.relativeAltitudeMetres * info.relativeAltitudeMetres);
    info.elevationDegrees =
        GeoMath::radToDeg(atan2(info.relativeAltitudeMetres, info.distanceMetres));

    info.navValid = isfinite(info.distanceMetres) &&
                    isfinite(info.bearingDegrees) &&
                    isfinite(info.elevationDegrees);
    return info;
}

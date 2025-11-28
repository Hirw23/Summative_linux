import temperature_ext

temps = [22.5, 23.0, 21.9, 24.1, 22.0, 23.3]

print("Temperatures:", temps)

print("Min:", temperature_ext.min_temp(temps))
print("Max:", temperature_ext.max_temp(temps))
print("Average:", temperature_ext.avg_temp(temps))
print("Variance:", temperature_ext.variance_temp(temps))
print("Count:", temperature_ext.count_readings(temps))


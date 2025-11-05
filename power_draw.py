

# V = I*R
# P = V*I


batt_rating = 12000 #(mah)
batt_volt = 22.2 #(V)
batt_energy = 268.4 #(Wh)

motor_max_curr = 50 #(A)

esc_volt = 12 #(V)
esc_currs = [8, 10, 20, 40] #(A)
esc_peak_currs = [12, 15, 30, 60] #(A)

gps_mod = 5 #(V)
pi_2040 = 5 #(V)
flight_controller_volt = 5 #(V)
flight_controller_curr = 500 #(mA)


# Calculate motor power draw
def motor_power(esc_volt, esc_currs, esc_peak_currs):
    peak_power_draw = 0
    min_power_draw = 0

    num = 1

    for option in esc_currs:
        print(num+')', option)
        num+=1

    print('Please select an option for motor current for each motor')

    choices = []
    for i in range(6):
        INVALID = True
        while(INVALID):
            sel = int(input(f'Select current for motor {i+1}: '))
            if(sel > 0 and sel <= len(esc_currs)):
                choices.append(sel)
                INVALID = False
            else:
                print('Invalid selection')

    for choice in choices:
        min_curr = esc_currs[choice - 1]
        min_power = min_curr * esc_volt
        min_power_draw += min_power

        peak_curr = esc_peak_currs[choice - 1]
        peak_power = peak_curr * esc_volt
        peak_power_draw += peak_power

    # min power draw, peak power draw
    return (min_power_draw, peak_power_draw)

# calculate board power draws (pi, gps, thermal_cam, )
 
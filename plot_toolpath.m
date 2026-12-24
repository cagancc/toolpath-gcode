zz = readtable('zigzag.csv');
of = readtable('offset.csv');
dr = readtable('drill.csv');

figure('Color', 'w', 'Position', [100 100 1200 380]);

subplot(1, 3, 1);
plot(zz.x, zz.y, 'b-', 'LineWidth', 1.2);
hold on;
rectangle('Position', [0 0 100 60], 'EdgeColor', 'k', 'LineWidth', 1.4);
axis equal; grid on;
xlim([-5 105]); ylim([-5 65]);  
xlabel('X (mm)'); ylabel('Y (mm)');
title('Zigzag Pocket Clearing');

subplot(1, 3, 2);
plot(of.x, of.y, 'Color', [0.85 0.33 0.10], 'LineWidth', 1.2);
hold on;
rectangle('Position', [0 0 100 60], 'EdgeColor', 'k', 'LineWidth', 1.4);
axis equal; grid on;
xlim([-5 105]); ylim([-5 65]);
xlabel('X (mm)'); ylabel('Y (mm)');
title('Inward Contour Offset');

subplot(1, 3, 3);
plot(dr.x, dr.y, 'ro', 'MarkerSize', 10, 'LineWidth', 2);
hold on;
rectangle('Position', [0 0 100 60], 'EdgeColor', 'k', 'LineWidth', 1.4);
axis equal; grid on;
xlim([-5 105]); ylim([-5 65]);
xlabel('X (mm)'); ylabel('Y (mm)');
title('Drilling Pattern');

exportgraphics(gcf, 'toolpath_plot.png', 'Resolution', 150);
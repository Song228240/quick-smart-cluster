import QtQuick 2.0
import QtQuick.Controls 2.12

Canvas {
    id: root

    property string fillStyle: "black"
    property string strokeStyle: "black"
    property real lineWidth: 10
    property string lineCap: "square"  // "butt" | "round" | "square"

    property var context: null

    function initContext(contextString) {
        if (!context) {
            context = getContext(contextString)
            return context;
        } else {
            console.log("Canvas Context has inited");
        }
    }

    function drawLineP2P(beginX, beginY, endX, endY) {
        if (!context) {
            return ;
        }
        context.strokeStyle = strokeStyle
        context.lineWidth = lineWidth
        context.lineCap = lineCap
        context.beginPath()
        context.moveTo(beginX, beginY)
        context.lineTo(endX, endY)
        context.stroke()
    }

    function drawCircle(centerX, centerY, radius,
                        beginAngle = 0,
                        endAngle = 2 * Math.PI,
                        rotate = 0,
                        fillType = "color",        // "color" | "gradient" | "transparent"
                        fillValue = "transparent", // 颜色值或渐变配置
                        strokeColor = "#000000",
                        strokeWidth = 1) {

        if (!context) return;

        context.save();

        // 移动到圆心并旋转
        context.translate(centerX, centerY);
        context.rotate(rotate * Math.PI / 180);

        // 绘制路径（注意：圆心在 0,0，因为已经 translate 了）
        context.beginPath();
        context.arc(0, 0, radius, beginAngle, endAngle);
        context.closePath(); // 闭合路径，确保填充完整

        // 填充处理
        if (fillType !== "transparent") {
            if (fillType === "gradient") {
                // fillValue 格式: {startX, startY, endX, endY, stops: [{pos, color}, ...]}
                var grad = context.createLinearGradient(
                            fillValue.startX, fillValue.startY,
                            fillValue.endX, fillValue.endY
                            );
                for (var i = 0; i < fillValue.stops.length; i++) {
                    grad.addColorStop(fillValue.stops[i].pos, fillValue.stops[i].color);
                }
                context.fillStyle = grad;
            } else {
                // 纯色填充
                context.fillStyle = fillValue;
            }
            context.fill();
        }

        // 描边处理
        if (strokeWidth > 0 && strokeColor !== "transparent") {
            context.strokeStyle = strokeColor;
            context.lineWidth = strokeWidth;
            context.lineCap = "round";
            context.stroke();
        }

        context.restore();
    }
}

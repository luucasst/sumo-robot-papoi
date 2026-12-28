Código robô sumô

peças utilizadas: Arduino nano, 2 motores de passo NEMA 17, 2 pontes h/drivers TB6600, 2 motores micro servo, regulador de tensão, e um sensor ultrassônico HC-SR04.

Os drivers TB6600 foram configurados com os switch 3 e 4, que utiliza o microstep 16 e 3200 de pulse nos motores.

o robô gira no sentido anti-horário caso o sensor não tenha nenhum valor de leitura ou tenha um valor maior que o definido(DISTANCIA_LIMITE), ao ler algo abaixo disso ele avança para frente e acelera ainda mais em uma leitura menor definida(DISTANCIA_RAMPA). 

INVERTE_E e INVERTE_D faz a inversão das respectivas rodas.

Os motores de passo sáo configurados para ao ligar irem para 0 graus e após 5 segundos irem para 90, os servos não são comumente utilizados nesse tipo de projeto, então podem ser retirado do código, que estão localizados no início dele e no void setup.

Não recomendo utilizar sem alterações.

O robô liga 5 segundos após sua inicialização.

Produzido em C++.
